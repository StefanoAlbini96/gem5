


#include "cpu/minor/I2CE_Cpp/accel_emul.hh"

#include "arch/arm/system.hh"


using namespace gem5;




//////////////////////////////////
//       Index_retrieval        //


// Index_retrieval::Index_retrieval(uint8_t vect_len, uint8_t idx_per_lane, uint8_t bits_per_idx, uint8_t mask)
Index_retrieval::Index_retrieval(int n_learners, int simd_lanes)
    :
    n_learners(n_learners),
    simd_lanes(simd_lanes),
    bits_per_idx(2),
    mask(0),
    indexes_per_lane(0),
    packed_indexes(simd_lanes),
    lane_sel_current(0),
    lane_shamt_current(0),
    has_more_idxs(false)
{}


void
Index_retrieval::set_packed_idxs_lane(int lane_idx, int new_value)
{
    this->packed_indexes[lane_idx] = new_value;
}

void
Index_retrieval::set_idx_params(uint16_t bits_per_idx_new, uint16_t mask_new, uint16_t lane_idx_new)
{
    this->bits_per_idx = bits_per_idx_new;
    this->mask = mask_new;
    this->indexes_per_lane = lane_idx_new;
}

vector<uint32_t>
Index_retrieval::mask_next_idxs()
{

    // printf(" -- mask_next_idxs() --\n");

    vector<uint32_t> indexes_res(this->simd_lanes);   // Extracted indexes

    uint32_t packed_lane;
    uint32_t index;
    int lane_shamt_tmp;

    uint16_t last_shamt_possible = (this->indexes_per_lane * this->bits_per_idx) - this->bits_per_idx;
    uint16_t shamt_mod = last_shamt_possible + this->bits_per_idx;
    shamt_mod = (shamt_mod == 0) ? 1 : shamt_mod;       // It cannot be 0

    uint32_t lane_sel = this->lane_sel_current;

    // printf("lane_sel = %d\n", lane_sel);
    // printf("last_shamt_possible = %d\n", last_shamt_possible);

    for(int lane=0; lane<this->simd_lanes; lane++){

        packed_lane = this->packed_indexes[lane_sel];

        lane_shamt_tmp = this->lane_shamt_current + (lane * this->bits_per_idx);
        int lane_shamt = lane_shamt_tmp % shamt_mod;


        // Extract the index
        index = packed_lane >> lane_shamt;
        index = index & this->mask;

        indexes_res[lane] = index;

        if( lane_shamt == last_shamt_possible ){
            int lane_sel_next = (lane_sel + 1) % this->simd_lanes;

            if(lane_sel_next < lane_sel){
                this->has_more_idxs = false;
            } else {
                lane_sel = lane_sel_next;
                this->has_more_idxs = true;
            }
        }


        // printf("[%d] packed: %d |  shamt: %d | idx: %d | has_more: %d\n", lane, packed_lane, lane_shamt, index, this->has_more_idxs);
    }


    // Update the shamt for the next call
    lane_shamt_tmp = this->lane_shamt_current + (this->simd_lanes * this->bits_per_idx);
    this->lane_shamt_current = lane_shamt_tmp % shamt_mod;

    // Update the lane select
    this->lane_sel_current = lane_sel;

    return indexes_res;
}


void
Index_retrieval::reset()
{
    this->lane_sel_current = 0;
    this->has_more_idxs = true;
    this->lane_shamt_current = 0;
}


bool
Index_retrieval::can_continue()
{
    return this->has_more_idxs;
}


int
Index_retrieval::get_idxs_per_lane()
{
    return (this->indexes_per_lane);
}



//                              //
//////////////////////////////////


// // ------------------------------------------------------ //


//////////////////////////////////
//       Table_lookup           //


Table_lookup::Table_lookup(int n_learners, int simd_lanes)
    :
    n_learners(n_learners),
    simd_lanes(simd_lanes),
    codebooks(n_learners, vector<float>(CB_SIZE_MAX, 0.0)),
    weights(n_learners, vector<float>(simd_lanes, 0.0))
{
    printf("N learners = %d\n", this->n_learners);
    printf("simd_lanes = %d\n", this->simd_lanes);
}


void
Table_lookup::set_codebook_value(int learner, int lane, float value)
{
    if(learner >= this->n_learners){
        printf("ERROR! --> learner > n_learners in Table_lookup::set_codebook_value(). learner = %d\n", learner);
        exit(1);
    } else {
        this->codebooks[learner][lane] = value;
        // printf("\nSetting CB value [%d][%d] = %f\n", learner, lane, value);
    }
}





vector<float> 
Table_lookup::do_tbl(int cb_idx, vector<uint32_t> indexes)
{

    // resulting weights from the TBL operation
    vector<float>   weights_res(this->simd_lanes);

    for(int lane=0; lane<this->simd_lanes; lane++){
        weights_res[lane] = this->codebooks[cb_idx][indexes[lane]];
    }

    return weights_res;
}


//                              //
//////////////////////////////////


// ------------------------------------------------------ //


//////////////////////////////////
//       Compute                //


Compute::Compute(int n_learners, int simd_lanes)
    :
    n_learners(n_learners),
    simd_lanes(simd_lanes),
    tmp_results(n_learners, vector<float>(simd_lanes, 0.0))
{}



void
Compute::do_compute_step(int learner_idx, vector<float> activations, vector<float> weights)
{
    // printf("\n");
    for(int lane=0; lane<this->simd_lanes; lane++){
        // printf("\t[%d] %f += %f * %f\n", lane, this->tmp_results[learner_idx][lane], activations[lane], weights[lane]);
        this->tmp_results[learner_idx][lane] += activations[lane] * weights[lane];
    }
}



vector<float> 
Compute::get_tmp_results(int learner_idx)
{
    return this->tmp_results[learner_idx];
}


void 
Compute::reset()
{
    for(int learner=0; learner<this->n_learners; learner++){
        for(int lane=0; lane<this->simd_lanes; lane++){
            this->tmp_results[learner][lane] = 0.0;       
        }
    }
}


//                              //
//////////////////////////////////


// ------------------------------------------------------ //


//////////////////////////////////
//       Custom FU              //

AccelEMUL::AccelEMUL(const gem5::AccelEMULParams &params)
    :
    gem5::SimObject(params),
    n_learners(params.n_learners),
    simd_lanes(params.simd_lanes),
    res_tmp(params.n_learners),
    inputs_in(
        ACT_BUF_SIZE,
        vector<vector<float>>(
            params.n_learners,
            vector<float>(params.simd_lanes, 0.0)
        )
    ),
    in_ptr(0),
    ld_input_complete(false),
    n_simd_elements_loaded(0),
    has_more_inputs(false),
    idx_ret(params.n_learners, params.simd_lanes),
    tbl_lu(params.n_learners, params.simd_lanes),
    cmpt(params.n_learners, params.simd_lanes)
    {
        
        printf("--------------------\n");
        printf("Init of AccelEMUL()\n");
        printf("n_learners : %d\n", this->n_learners);
        printf("simd_lanes : %d\n", this->simd_lanes);
        printf("--------------------\n");


        numSteps
            .name("AccelEMUL.numSteps")
            .desc("Number of steps.");

        numUsefulSteps
            .name("AccelEMUL.numUsefulSteps")
            .desc("Number of useful steps.");

        miscountedCC
            .name("AccelEMUL.miscountedCC")
            .desc("Number of CC miscounted for the lifetime of the accelerator.");

        miscountedSeconds
            .name("AccelEMUL.miscountedSeconds")
            .desc("Number of seconds miscounted for the lifetime of the accelerator.");
    
    }


void 
AccelEMUL::ld_codebooks(int learner, int lane, float cb_word, uint8_t cb_size)
{
    this->tbl_lu.set_codebook_value(learner, lane, cb_word);


    uint16_t idx_bits = uint16_t(log2_pow2(cb_size));
    uint16_t mask = mask_gen(idx_bits);
    uint16_t indexes_per_lane = (uint16_t)(LANE_BITS / idx_bits);
    
    this->idx_ret.set_idx_params(idx_bits, mask, indexes_per_lane);
}


void 
AccelEMUL::load_packed_idxs(int lane, uint32_t idx_word)
{
    // printf("New indexes packed: %d\n", idx_word);
    this->idx_ret.set_packed_idxs_lane(lane, idx_word);

    // Set all the other lanes to 0
    // printf("Now setting the remaining lanes to 0.... [%d, %d]\n", (lane+1), (this->simd_lanes));
    for(int ln=(lane+1); ln<this->simd_lanes; ln++){
        this->idx_ret.set_packed_idxs_lane(ln, 0);
    }

    // Reset the get_idx module
    this->idx_ret.reset();
}

void 
AccelEMUL::notify_ld_complete()
{
    // printf("LD IDXS complete!\n");
    this->ld_input_complete = true;
}



int 
AccelEMUL::get_n_learners()
{
    return this->n_learners;
}


void 
AccelEMUL::ld_tmp_res(int learner_id, float val)
{
    res_tmp[learner_id] = val;

    this->cmpt.reset();
}


void
AccelEMUL::ld_inputs(int learner, int lane, int in_idx, float input_val)
{
    // this->inputs_in[learner][lane][in_idx] = input_val;
    this->inputs_in[in_idx][learner][lane] = input_val;

    // Set all the subsequent ones to 0
    for(int idx=(in_idx+1); idx<ACT_BUF_SIZE; idx++){
        // this->inputs_in[learner][lane][idx] = 0.0;
        this->inputs_in[idx][learner][lane] = 0.0;
    }

    this->in_ptr = 0;

    // printf("Loaded input [%d][%d][%d] = %f\n", in_idx, learner, lane, this->inputs_in[in_idx][learner][lane]);
}


void 
AccelEMUL::set_n_loads(uint32_t simd_lds)
{
    this->n_simd_elements_loaded = simd_lds;

    this->in_ptr = 0;
}


bool 
AccelEMUL::is_ld_complete()
{
    return this->ld_input_complete;

}


vector<vector<float>>
AccelEMUL::get_next_inputs()
{

    vector<vector<float>> new_inputs(
        this->n_learners, 
        vector<float>(this->simd_lanes, 0.0)
    );


    for(int learner=0; learner<this->n_learners; learner++){
        new_inputs[learner] = this->inputs_in[this->in_ptr][learner];
    }

    this->in_ptr++;

    if(this->in_ptr >= this->n_simd_elements_loaded){
        this->has_more_inputs = false;
    } else {
        this->has_more_inputs = true;
    }

    return new_inputs;

}



void 
AccelEMUL::compute_enable()
{

    this->ld_input_complete = false;

    int tot_inputs = (this->n_simd_elements_loaded);
    int tot_idxs_words = this->idx_ret.get_idxs_per_lane();


    // Pick the minimum
    int n_steps = tot_inputs > tot_idxs_words ? tot_idxs_words : tot_inputs;

    // Work-around to match the HW implementation and to be able to count the extra non-needed steps
    // In practice is doing all the unpacking, even when not needed.
    int n_steps_all = tot_idxs_words;

    // printf("INPUTS = %d | INDEXES = %d\n", tot_inputs, tot_idxs_words);
    // printf("n_steps = %d  | n_steps_all = %d\n", n_steps, n_steps_all);

    vector<vector<float>>   inputs(
        this->n_learners, 
        vector<float>(this->simd_lanes, 0.0)
    );

    for(int step=0; step<n_steps_all; step++){

        ++numSteps;


        // printf("\n============= STEP %d =============\n", step);

        // I extract new inputs only when I am unpacking actually meaningful indexes
        // Otherwise I set them to 0.0
        if(step < n_steps){
            // printf("Get new inputs...\n");
            inputs = this->get_next_inputs();
            ++numUsefulSteps;
        } else {
            inputs.assign(this->n_learners, vector<float>(this->simd_lanes, 0.0));
        }


        vector<uint32_t>        indexes = this->idx_ret.mask_next_idxs();


        for(int learner=0; learner<this->n_learners; learner++){

            vector<float> weights = this->tbl_lu.do_tbl(learner, indexes);

            this->cmpt.do_compute_step(learner, inputs[learner], weights);

            // printf("\n ==== Learner %d ====\n", learner);
            // for(int lane=0; lane<this->simd_lanes; lane++){
            //     printf("[%d] %d --> %f * %f = %f\n", lane, indexes[lane], inputs[learner][lane], weights[lane], tmp[lane]);
            // printf("TMP res = %f\n", tmp[lane]);
            // }
        }

    }


    miscountedCC = (static_cast<int>(numSteps.value()) - static_cast<int>(numUsefulSteps.value()));

    miscountedSeconds = (
        static_cast<int>(miscountedCC.value())
        * 250                           // convert to ticks
        / gem5::sim_clock::Frequency    // get the seconds
    );
}




float 
AccelEMUL::reduce_simd(vector<float> simd_tmp)
{
    float res = 0.0;

    for(int lane=0; lane<this->simd_lanes; lane++){
        res += simd_tmp[lane];
    }

    return res;
}


void
AccelEMUL::reduce_enable()
{

    // printf("Reducing .....\n");
    for(int learner=0; learner<this->n_learners; learner++){

        vector<float> tmp = this->cmpt.get_tmp_results(learner);
        this->res_tmp[learner] += reduce_simd(tmp);

        // printf("Learner [%d] = %f\n", learner, this->res_tmp[learner]);
    }
}

float
AccelEMUL::get_out_value(int learner_id)
{   
    // printf("Returning out value [%d] = %f\n", learner_id, this->res_tmp[learner_id]);
    return this->res_tmp[learner_id];
}


//                              //
//////////////////////////////////
