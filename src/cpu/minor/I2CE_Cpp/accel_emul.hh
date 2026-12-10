#ifndef __SRC_ACCEL_EMUL_HH__
#define __SRC_ACCEL_EMUL_HH__


#include "sim/eventq.hh"

#include "sim/sim_object.hh"

#include "base/statistics.hh"
#include "sim/core.hh"

#include "cpu/minor/cpu.hh"
#include "cpu/minor/func_unit.hh"
#include "base/types.hh"
#include <iostream>
#include <numeric>
#include <vector>


#include "cpu/minor/I2CE_systemC/definitions.hh"

using namespace std;

namespace gem5 {

using namespace minor;

class MinorCPU;

class AccelEMULParams;



class Index_retrieval {

  private:


    ///////////////////
    // HW parameters //
    ///////////////////
    
    int n_learners;
    int simd_lanes;

    ///////////////////

//     uint8_t vect_len;

//     uint8_t idx_per_lane;

//     uint8_t bits_per_idx;

//     uint8_t mask;

    /** 
    * How many bits to represent an index
    */
    uint16_t bits_per_idx;


    /** 
    * Mask to extract an index
    */
    uint16_t mask;


    /** 
    * Number of indexes that are packed in a lane
    */
    uint16_t indexes_per_lane;


    /**
     * Vector of indexes packed in 32-bit words
     */
    vector<uint32_t> packed_indexes;

    /**
    * Points to the current lane to unpack
    */
    uint32_t lane_sel_current;


    /**
    * Current shift amount for the lane
    */
    uint32_t lane_shamt_current;

    
    /**
    * Registers if the module can extract more indexes
    */
    bool has_more_idxs;



  public:
    Index_retrieval(int n_learners, int simd_lanes);


    void set_packed_idxs_lane(int lane_idx, int new_value);

    void set_idx_params(uint16_t bits_per_idx_new, uint16_t mask_new, uint16_t lane_idx_new);
    
    vector<uint32_t>mask_next_idxs();

    void reset();

    bool can_continue();
    
    int get_idxs_per_lane();

};





class Table_lookup {

  private:


    ///////////////////
    // HW parameters //
    ///////////////////
    
    int n_learners;
    int simd_lanes;

    ///////////////////

    vector<vector<float>> codebooks;
    vector<vector<float>> weights;

  public:
    Table_lookup(int n_learners, int simd_lanes);

    void set_codebook_value(int learner, int lane, float value);

    // vector<float> get_codebook_byIdx(uint8_t idx);

    // vector<vector<float>> get_weights();


    vector<float> do_tbl(int cb_idx, vector<uint32_t> indexes);

};





class Compute {

  private:


    ///////////////////
    // HW parameters //
    ///////////////////
    
    int n_learners;
    int simd_lanes;

    ///////////////////

    // These are the temporary results that are accumulated
    vector< vector <float> >  tmp_results;


//     uint8_t vect_len;

//     /**
//      * Number of interleaved input vectors. Should be equal to the number of codebooks
//      */
//     uint8_t n_inputs;

//     /**
//      * Store the inputs (activations) for the different learners
//      */
//     vector<vector<float>> inputs;


//     /**
//      * Keeps the pointer to the next input to load.
//      * Gets updated after loading each input lane
//      */
//     float *input_ptr;



//     /**
//      * Accumulate the results of the input-weights multiplication
//      */
//     vector<vector<float>> accumulators;


//     /**
//      * These are the already computed values that are read from memory.
//      * They are used to update the final value, adding them to the current out_vals and storing back
//      */
//     vector<float> out_mem_tmp;

//     /**
//      * Final results of a chain of operations. The basically contain the reduced accumulators.
//      * One element per each learner (interleaved)
//      */
//     vector<float> out_vals;


  public:
    Compute(int n_learners, int simd_lanes);


    void do_compute_step(int learner_idx, vector<float> activations, vector<float> weights);


    vector<float> get_tmp_results(int learner_idx);


    void reset();

//     void set_inputs_lane(uint8_t in_idx, uint8_t lane_idx, float value, bool pred_value);


//     void set_out_mem_tmp(uint8_t in_idx, float value);

//     void add_outputs();

//     float get_out_val(uint8_t lane_idx);

//     void set_in_ptr(float *val);
//     float* get_in_ptr();
//     void increment_in_ptr(uint8_t bytes_update);

//     void vect_mult(vector<vector<float>> weights, vector<bool> pred);

//     void reduce();

//     void reset_out();

};








class AccelEMUL : public gem5::SimObject
{
  private:

    ///////////////////
    // HW parameters //
    ///////////////////
    
    int n_learners;
    int simd_lanes;

    ///////////////////


    // Holds the temporary result for each learner
    vector<float> res_tmp;

    // Buffer of SIMD elements holding the inputs per each learner
    vector<vector<vector<float>>> inputs_in;

    // Points at the next activation SIMD element from the input buffer 
    int in_ptr;

    // Registers if the indexes are fully loaded and we can proceed with the compute
    bool ld_input_complete;

    // Number of SIMD elements of activations / inputs loaded to be processed
    int n_simd_elements_loaded;

    // Registers if there are more SIMD activations to be processed
    int has_more_inputs;

    Index_retrieval idx_ret;
    Table_lookup tbl_lu;
    Compute cmpt;



    gem5::statistics::Scalar numSteps;
    gem5::statistics::Scalar numUsefulSteps;
    gem5::statistics::Scalar miscountedCC;
    gem5::statistics::Scalar miscountedSeconds;


    // /**
    //  * Gets set at the beginning of the process() method.
    //  * Determines which lanes are executed for the next processing iteration.
    //  */
    // vector<bool> predicate;


    // /**
    //  * Keeps track of how many indexes are missing from the current processed lane.
    //  * This is set in the beginning and decreased every time a new index is processed.
    //  * Is used to determine how many lanes should be active. 
    //  */
    // uint8_t missing_lane;


    // vector<uint32_t> unpkd_idxs;
    // vector<vector<float>> w;


  public:
    AccelEMUL(const gem5::AccelEMULParams &params);


    void ld_codebooks(int learner, int lane, float cb_word, uint8_t cb_size);


    void load_packed_idxs(int lane, uint32_t idx_word);



    // void load_inputs(uint8_t in_idx, uint8_t lane_idx, float value);


    // /**
    //  * Load the previously computed output into the proper lane of the register
    //  */
    // void load_out_tmp(uint8_t in_idx, float value);


    // /**
    //  * Updates the output by summing the current value with the one loaded from memory.
    //  */
    // void acc_out();


    // float get_out_val(uint8_t lane_idx);


    // void compute_step(uint8_t pred_upper_bound);


    // void reduce_acc();


    // void reset_out_vals();

    // void set_input_ptr(float *ptr);
    // float* get_input_ptr();

    // void set_missing_lane(uint8_t miss_lane);

    // void update_input_pointer(uint8_t bytes_update);

    // void getIdxs();
    // void doTbl();
    // void doMac();




    

    int get_n_learners();

    void ld_tmp_res(int learner_id, float val);

    void ld_inputs(int learner, int lane, int in_idx, float input_val);

    void set_n_loads(uint32_t simd_lds);

    void notify_ld_complete();

    bool is_ld_complete();

    vector<vector<float>> get_next_inputs();

    void compute_enable();

    float reduce_simd(vector<float> simd_tmp);

    void reduce_enable();
  
    float get_out_value(int learner_id);


  // void ld_codebooks(int learner, int lane, float cb_word, uint8_t cb_size);

  // void load_packed_idxs(int lane, uint32_t idx_word);

  // float get_out_value(int learner_id);

};

} // GEM5





#endif
