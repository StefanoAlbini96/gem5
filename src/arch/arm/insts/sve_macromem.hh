/*
 * Copyright (c) 2018 ARM Limited
 * All rights reserved
 *
 * The license below extends only to copyright in the software and shall
 * not be construed as granting a license to any other intellectual
 * property including but not limited to intellectual property relating
 * to a hardware implementation of the functionality of the software
 * licensed hereunder.  You may use the software subject to the license
 * terms below provided that you ensure that this notice is replicated
 * unmodified and in its entirety in all distributions of the software,
 * modified or unmodified, in source code or in binary form.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met: redistributions of source code must retain the above copyright
 * notice, this list of conditions and the following disclaimer;
 * redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the
 * documentation and/or other materials provided with the distribution;
 * neither the name of the copyright holders nor the names of its
 * contributors may be used to endorse or promote products derived from
 * this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef __ARCH_ARM_SVE_MACROMEM_HH__
#define __ARCH_ARM_SVE_MACROMEM_HH__

#include "arch/arm/generated/decoder.hh"
#include "arch/arm/insts/pred_inst.hh"

namespace gem5
{

namespace ArmISA {

template <typename Element,
         template <typename> class MicroopLdMemType,
         template <typename> class MicroopDeIntrlvType>
class SveLdStructSS : public PredMacroOp
{
  protected:
    RegIndex dest;
    RegIndex gp;
    RegIndex base;
    RegIndex offset;
    uint8_t numregs;

  public:
    SveLdStructSS(const char* mnem, ExtMachInst machInst, OpClass __opClass,
            RegIndex _dest, RegIndex _gp, RegIndex _base,
            RegIndex _offset, uint8_t _numregs)
        : PredMacroOp(mnem, machInst, __opClass),
          dest(_dest), gp(_gp), base(_base), offset(_offset), numregs(_numregs)
    {
        numMicroops = numregs * 2;

        microOps = new StaticInstPtr[numMicroops];

        for (int i = 0; i < numregs; ++i) {
            microOps[i] = new MicroopLdMemType<Element>(
                    mnem, machInst, static_cast<RegIndex>(INTRLVREG0 + i),
                    _gp, _base, _offset, _numregs, i);
        }
        for (int i = 0; i < numregs; ++i) {
            microOps[i + numregs] = new MicroopDeIntrlvType<Element>(
                    mnem, machInst, static_cast<RegIndex>((_dest + i) % 32),
                    _numregs, i, this);
        }

        microOps[0]->setFirstMicroop();
        microOps[numMicroops - 1]->setLastMicroop();

        for (StaticInstPtr *uop = microOps; !(*uop)->isLastMicroop(); uop++) {
            (*uop)->setDelayedCommit();
        }
    }

    Fault
    execute(ExecContext *, trace::InstRecord *) const override
    {
        panic("Execute method called when it shouldn't!");
        return NoFault;
    }

    std::string
    generateDisassembly(Addr pc,
                        const loader::SymbolTable *symtab) const override
    {
        std::stringstream ss;
        printMnemonic(ss, "", false);
        ccprintf(ss, "{");
        for (int i = 0; i < numregs; ++i) {
            printVecReg(ss, (dest + i) % 32, true);
            if (i < numregs - 1)
                ccprintf(ss, ", ");
        }
        ccprintf(ss, "}, ");
        printVecPredReg(ss, gp);
        ccprintf(ss, "/z, [");
        printIntReg(ss, base);
        ccprintf(ss, ", ");
        printIntReg(ss, offset);
        ccprintf(ss, "]");
        return ss.str();
    }
};

template <typename Element,
         template <typename> class MicroopStMemType,
         template <typename> class MicroopIntrlvType>
class SveStStructSS : public PredMacroOp
{
  protected:
    RegIndex dest;
    RegIndex gp;
    RegIndex base;
    RegIndex offset;
    uint8_t numregs;

  public:
    SveStStructSS(const char* mnem, ExtMachInst machInst, OpClass __opClass,
            RegIndex _dest, RegIndex _gp, RegIndex _base,
            RegIndex _offset, uint8_t _numregs)
        : PredMacroOp(mnem, machInst, __opClass),
          dest(_dest), gp(_gp), base(_base), offset(_offset), numregs(_numregs)
    {
        numMicroops = numregs * 2;

        microOps = new StaticInstPtr[numMicroops];

        for (int i = 0; i < numregs; ++i) {
            microOps[i] = new MicroopIntrlvType<Element>(
                    mnem, machInst, static_cast<RegIndex>(INTRLVREG0 + i),
                    _dest, _numregs, i, this);
        }

        for (int i = 0; i < numregs; ++i) {
            microOps[i + numregs] = new MicroopStMemType<Element>(
                    mnem, machInst, static_cast<RegIndex>(INTRLVREG0 + i),
                    _gp, _base, _offset, _numregs, i);
        }

        microOps[0]->setFirstMicroop();
        microOps[numMicroops - 1]->setLastMicroop();

        for (StaticInstPtr *uop = microOps; !(*uop)->isLastMicroop(); uop++) {
            (*uop)->setDelayedCommit();
        }
    }

    Fault
    execute(ExecContext *, trace::InstRecord *) const override
    {
        panic("Execute method called when it shouldn't!");
        return NoFault;
    }

    std::string
    generateDisassembly(Addr pc,
                        const loader::SymbolTable *symtab) const override
    {
        std::stringstream ss;
        printMnemonic(ss, "", false);
        ccprintf(ss, "{");
        for (int i = 0; i < numregs; ++i) {
            printVecReg(ss, (dest + i) % 32, true);
            if (i < numregs - 1)
                ccprintf(ss, ", ");
        }
        ccprintf(ss, "}, ");
        printVecPredReg(ss, gp);
        ccprintf(ss, ", [");
        printIntReg(ss, base);
        ccprintf(ss, ", ");
        printIntReg(ss, offset);
        ccprintf(ss, "]");
        return ss.str();
    }
};


template <typename Element,
         template <typename> class MicroopLdMemType,
         template <typename> class MicroopDeIntrlvType>
class SveLdStructSI : public PredMacroOp
{
  protected:
    RegIndex dest;
    RegIndex gp;
    RegIndex base;
    int64_t imm;
    uint8_t numregs;

  public:
    SveLdStructSI(const char* mnem, ExtMachInst machInst, OpClass __opClass,
            RegIndex _dest, RegIndex _gp, RegIndex _base,
            int64_t _imm, uint8_t _numregs)
        : PredMacroOp(mnem, machInst, __opClass),
          dest(_dest), gp(_gp), base(_base), imm(_imm), numregs(_numregs)
    {
        numMicroops = numregs * 2;

        microOps = new StaticInstPtr[numMicroops];

        for (int i = 0; i < numregs; ++i) {
            microOps[i] = new MicroopLdMemType<Element>(
                    mnem, machInst, static_cast<RegIndex>(INTRLVREG0 + i),
                    _gp, _base, _imm, _numregs, i);
        }
        for (int i = 0; i < numregs; ++i) {
            microOps[i + numregs] = new MicroopDeIntrlvType<Element>(
                    mnem, machInst, static_cast<RegIndex>((_dest + i) % 32),
                    _numregs, i, this);
        }

        microOps[0]->setFirstMicroop();
        microOps[numMicroops - 1]->setLastMicroop();

        for (StaticInstPtr *uop = microOps; !(*uop)->isLastMicroop(); uop++) {
            (*uop)->setDelayedCommit();
        }
    }

    Fault
    execute(ExecContext *, trace::InstRecord *) const override
    {
        panic("Execute method called when it shouldn't!");
        return NoFault;
    }

    std::string
    generateDisassembly(Addr pc,
                        const loader::SymbolTable *symtab) const override
    {
        std::stringstream ss;
        printMnemonic(ss, "", false);
        ccprintf(ss, "{");
        for (int i = 0; i < numregs; ++i) {
            printVecReg(ss, (dest + i) % 32, true);
            if (i < numregs - 1)
                ccprintf(ss, ", ");
        }
        ccprintf(ss, "}, ");
        printVecPredReg(ss, gp);
        ccprintf(ss, "/z, [");
        printIntReg(ss, base);
        if (imm != 0) {
            ccprintf(ss, ", #%d, MUL VL", imm);
        }
        ccprintf(ss, "]");
        return ss.str();
    }
};














template <typename Element,
         template <typename> class MicroopLdMemType,
         template <typename> class MicroopDeIntrlvType>
class SveLdStructSICus : public PredMacroOp
{
  protected:
    uint8_t upPredLane;
    RegIndex base;
    int64_t imm;
    uint8_t numregs;

  public:
    SveLdStructSICus(const char* mnem, ExtMachInst machInst, OpClass __opClass,
            uint8_t _upPredLane, RegIndex _base,
            int64_t _imm, uint8_t _numregs)
        : PredMacroOp(mnem, machInst, __opClass),
          upPredLane(_upPredLane),      // Here I pass a immediate the index of the last active lane
          base(_base),
          imm(_imm),
          numregs(_numregs)
    {
        numMicroops = numregs * 2;

        microOps = new StaticInstPtr[numMicroops];

        for (int i = 0; i < numregs; ++i) {
            microOps[i] = new MicroopLdMemType<Element>(
                    mnem, machInst, static_cast<RegIndex>(INTRLVREG0 + i),
                    _upPredLane, _base, _imm, _numregs, i);
        }
        for (int i = 0; i < numregs; ++i) {
            microOps[i + numregs] = new MicroopDeIntrlvType<Element>(
                    mnem, machInst,
                    _numregs, i, this);
        }

        microOps[0]->setFirstMicroop();
        microOps[numMicroops - 1]->setLastMicroop();

        for (StaticInstPtr *uop = microOps; !(*uop)->isLastMicroop(); uop++) {
            (*uop)->setDelayedCommit();
        }
    }

    Fault
    execute(ExecContext *, trace::InstRecord *) const override
    {
        panic("Execute method called when it shouldn't!");
        return NoFault;
    }

    std::string
    generateDisassembly(Addr pc,
                        const loader::SymbolTable *symtab) const override
    {
        std::stringstream ss;
        printMnemonic(ss, "", false);
        ccprintf(ss, "{");
        for (int i = 0; i < numregs; ++i) {
            // printVecReg(ss, (dest + i) % 32, true);
            if (i < numregs - 1)
                ccprintf(ss, ", ");
        }
        ccprintf(ss, "}, ");
        ccprintf(ss, "/z, [");
        printIntReg(ss, base);
        if (imm != 0) {
            ccprintf(ss, ", #%d, MUL VL", imm);
        }
        ccprintf(ss, "]");
        return ss.str();
    }
};












template <typename Element,
         template <typename> class MicroopLdMemType,
         template <typename> class MicroopDeIntrlvType>
class SveLdStructSI_I2CE_LoadCB : public PredMacroOp
{
  protected:
    RegIndex dest;
    uint8_t n_iters;
    RegIndex gp;
    RegIndex base;
    int64_t imm;
    uint8_t numregs;
    uint8_t cb_size_exp;
    uint8_t cb_size;

  public:
    SveLdStructSI_I2CE_LoadCB(const char* mnem, ExtMachInst machInst, OpClass __opClass,
            uint8_t _n_iters, RegIndex _gp, RegIndex _base,
            int64_t _imm, uint8_t _numregs, uint8_t _cb_size_exp)
        : PredMacroOp(mnem, machInst, __opClass),
          n_iters(_n_iters), gp(_gp), base(_base), imm(_imm), numregs(_numregs), cb_size_exp(_cb_size_exp)
    {

        // Destination is not really used since the loaded values go into the accelerator
        // I just use a mock value
        // TODO: remove the dest input from the custom DeInterlv constructor
        dest = 2;

        // printf("==== CUS LD CB ===== --> n_iters = %d\n", n_iters);

        // The actual CB size to load is given by 2^cb_size_exp
        cb_size = 1;
        for(int e=0; e<cb_size_exp; e++){
            cb_size *= 2;
        }
        
        uint8_t n_microOps_per_iter = (numregs * 2);
        numMicroops = (n_microOps_per_iter * n_iters);
        microOps = new StaticInstPtr[numMicroops];
        
        uint8_t ld_imm = imm;

        // printf("N-ITERS = %d --> N-uOP = %d\n", n_iters, numMicroops);
        // printf("N regs = %d\n", numregs);
        

        for(uint8_t it=0; it<n_iters; it++){
            // printf("=====  ADDING instructions for IT = %d =====\n", it);

            uint8_t base_uop_idx = (it * n_microOps_per_iter);
            // printf("BAse uop idx = %d\n", base_uop_idx);
            
            
            // IMM makes sure we are accessing subsequent interleaved data, skipping the previous ones.
            ld_imm = imm + (it * numregs);
            // printf("ld_imm = %d\n", ld_imm);

            // LOAD interleaved
            for (int i = 0; i < numregs; ++i) {
                // printf("Adding LD uOp[%d]\n", base_uop_idx + i);
                microOps[base_uop_idx + i] = new MicroopLdMemType<Element>(
                        mnem, machInst, static_cast<RegIndex>(INTRLVREG0 + i),
                        gp, base, ld_imm, numregs, i, cb_size);
            }

            // De-interleave
            for (int i = 0; i < numregs; ++i) {
                // printf("Adding DeInterl uOp[%d]\n", base_uop_idx + (i + numregs));
                microOps[base_uop_idx + (i + numregs)] = new MicroopDeIntrlvType<Element>(
                        mnem, machInst, static_cast<RegIndex>((dest + i) % 32),
                        numregs, i, cb_size, it, this);
                }   



        }

        // for (int i = 0; i < numregs; ++i) {
        //     microOps[i] = new MicroopLdMemType<Element>(
        //             mnem, machInst, static_cast<RegIndex>(INTRLVREG0 + i),
        //             _gp, _base, _imm, _numregs, i, cb_size);
        // }
        // for (int i = 0; i < numregs; ++i) {
        //     microOps[i + numregs] = new MicroopDeIntrlvType<Element>(
        //             mnem, machInst, static_cast<RegIndex>((dest + i) % 32),
        //             _numregs, i, cb_size, this);
        // }

        microOps[0]->setFirstMicroop();
        microOps[numMicroops - 1]->setLastMicroop();

        for (StaticInstPtr *uop = microOps; !(*uop)->isLastMicroop(); uop++) {
            (*uop)->setDelayedCommit();
        }
    }

    Fault
    execute(ExecContext *, trace::InstRecord *) const override
    {
        panic("Execute method called when it shouldn't!");
        return NoFault;
    }

    std::string
    generateDisassembly(Addr pc,
                        const loader::SymbolTable *symtab) const override
    {
        std::stringstream ss;
        printMnemonic(ss, "", false);
        ccprintf(ss, "{");
        for (int i = 0; i < numregs; ++i) {
            printVecReg(ss, (dest + i) % 32, true);
            if (i < numregs - 1)
                ccprintf(ss, ", ");
        }
        ccprintf(ss, "}, ");
        printVecPredReg(ss, gp);
        ccprintf(ss, "/z, [");
        printIntReg(ss, base);
        if (imm != 0) {
            ccprintf(ss, ", #%d, MUL VL", imm);
        }
        ccprintf(ss, "]");
        return ss.str();
    }
};
















template <typename Element,
         template <typename> class MicroopLdMemType,
         template <typename> class MicroopDeIntrlvType>
class SveLdStructSICus_multiInputs : public PredMacroOp
{
  protected:
    uint16_t n_loads;         // How many lanes of packed indexes will be process --> used to determine how many inputs to load
    RegIndex upPredLane;
    RegIndex base;
    uint8_t numregs;

  public:
    SveLdStructSICus_multiInputs(const char* mnem, ExtMachInst machInst, OpClass __opClass,
            uint16_t _n_loads, RegIndex _upPredLane, RegIndex _base,
            uint8_t _numregs)
        : PredMacroOp(mnem, machInst, __opClass),
          n_loads(_n_loads),
          upPredLane(_upPredLane),
          base(_base),
          numregs(_numregs)
    {

        // Up Pred Lane for the load.
        // int elems_per_lane = 16;

        uint8_t ld_imm = 0;

        uint8_t n_microOps_per_iter = (numregs * 2);
        numMicroops = n_microOps_per_iter * n_loads;
        microOps = new StaticInstPtr[numMicroops];

        // printf("\n==============================\n");
        // printf("SC_LOAD_INPUTS machInst=0x%016llx\n", (unsigned long long)machInst);
        // printf("N SIMD loads = %d\n", n_loads);
        // printf("UpPredLane = %d\n", upPredLane);
        // printf("N learners = %d\n", numregs);
        // printf("Num microops = %d\n", numMicroops);
        

        for(int it=0; it<n_loads; it++){
            uint8_t base_uop_idx = (it * n_microOps_per_iter);
            
            uint8_t use_pred = 0;
            if(it == (n_loads - 1)){
                use_pred = 1;
            }

            // By default, load all the lanes, unless it is the last LOAD
            // printf("Adding a LD with use_pred = %d\n", use_pred);

            // printf("# load [%d]  --> imm = %d\n", it, ld_imm);

            // LOAD
            for(int i=0; i<numregs; i++){
                microOps[base_uop_idx + i] = new MicroopLdMemType<Element>(
                        mnem, machInst, static_cast<RegIndex>(INTRLVREG0 + i),
                        upPredLane, _base, ld_imm, _numregs, i, use_pred);
            }
            // printf("LD added\n");

            // printf("Adding a DEINT\n");

            // DE-INTERLEAVE
            for (int i = 0; i < numregs; ++i) {

                use_pred = 0;
                if(it == (n_loads - 1)){
                    if(i == (numregs - 1))
                    use_pred = 1;
                }

                // printf("DE INTERL decoding --> use_pred = %d\n", use_pred);

                microOps[base_uop_idx + (i + numregs)] = new MicroopDeIntrlvType<Element>(
                        mnem, machInst,
                        _numregs, i, this, it, use_pred, n_loads);
            }

            // TODO: update based on the SIMD width
            // ld_imm += numregs + 4;
            ld_imm += numregs;

        //     printf("DEINT added\n");
        }

        // Set to 0 all the other inputs of the accelerator
        

        // printf("Added them all \n");

        microOps[0]->setFirstMicroop();
        microOps[numMicroops - 1]->setLastMicroop();


        // printf("Done\n");

        for (StaticInstPtr *uop = microOps; !(*uop)->isLastMicroop(); uop++) {
            (*uop)->setDelayedCommit();
        }
    }

    Fault
    execute(ExecContext *, trace::InstRecord *) const override
    {
        panic("Execute method called when it shouldn't!");
        return NoFault;
    }

    std::string
    generateDisassembly(Addr pc,
                        const loader::SymbolTable *symtab) const override
    {
        std::stringstream ss;
        printMnemonic(ss, "", false);
        ccprintf(ss, "{");
        for (int i = 0; i < numregs; ++i) {
            // printVecReg(ss, (dest + i) % 32, true);
            if (i < numregs - 1)
                ccprintf(ss, ", ");
        }
        ccprintf(ss, "}, ");
        ccprintf(ss, "/z, [");
        printIntReg(ss, base);
        ccprintf(ss, "]");
        return ss.str();
    }
};



















template <typename Element,
         template <typename> class MicroopLdMemType,
         template <typename> class MicroopAddType,
         template <typename, typename> class MicroopStMemType>
class SveLdAddStStructSICus : public PredMacroOp
{
  protected:
    uint8_t upPredLane;
    RegIndex base;
    int64_t imm;
    uint8_t numregs;

  public:
    SveLdAddStStructSICus(const char* mnem, ExtMachInst machInst, OpClass __opClass,
            RegIndex _dest, uint8_t _upPredLane, RegIndex _base, int64_t _imm)
        : PredMacroOp(mnem, machInst, __opClass),
          upPredLane(_upPredLane),      // Here I pass a immediate the index of the last active lane
          base(_base),
          imm(_imm)
    {
        // For each register, I need a LD + ADD + ST
        numMicroops = 3;

        microOps = new StaticInstPtr[numMicroops];

        // Add the LD micro-op
        // Loads one out value per lane
        // static const char* dbg_mnem = "testLD";
        microOps[0] = new MicroopLdMemType<Element>(
                    mnem, machInst, _dest, upPredLane,
                    _base, _imm);

        // Add the ADD micro-op
        // dbg_mnem = "testADD";
        microOps[1] = new MicroopAddType<Element>(
                    mnem, machInst, _dest, _dest);

        // Add the ST micro-op
        // dbg_mnem = "testST";
        microOps[2] = new MicroopStMemType<float, float>(
                    mnem, machInst, _dest, upPredLane,
                    _base, _imm);

        // printf("MICROOPS adr: \n");
        // std::cout << microOps[0] << std::endl;
        // std::cout << microOps[1] << std::endl;
        // std::cout << microOps[2] << std::endl;

        microOps[0]->setFirstMicroop();
        microOps[numMicroops - 1]->setLastMicroop();

        for (StaticInstPtr *uop = microOps; !(*uop)->isLastMicroop(); uop++) {
            (*uop)->setDelayedCommit();
        }
    }

    Fault
    execute(ExecContext *, trace::InstRecord *) const override
    {
        panic("Execute method called when it shouldn't!");
        return NoFault;
    }

    std::string
    generateDisassembly(Addr pc,
                        const loader::SymbolTable *symtab) const override
    {
        std::stringstream ss;
        printMnemonic(ss, "", false);
        ccprintf(ss, "{");
        for (int i = 0; i < numregs; ++i) {
            // printVecReg(ss, (dest + i) % 32, true);
            if (i < numregs - 1)
                ccprintf(ss, ", ");
        }
        ccprintf(ss, "}, ");
        ccprintf(ss, "/z, [");
        printIntReg(ss, base);
        if (imm != 0) {
            ccprintf(ss, ", #%d, MUL VL", imm);
        }
        ccprintf(ss, "]");
        return ss.str();
    }
};














template <typename Element,
         template <typename> class MicroopLdMemType,
         template <typename, typename> class MicroopStMemType>
class SveLdAddStStructSICus_I2CE_SC : public PredMacroOp
{
  protected:
    RegIndex gp;
    RegIndex base;
    int64_t imm;
    uint8_t numregs;

  public:
    SveLdAddStStructSICus_I2CE_SC(const char* mnem, ExtMachInst machInst, OpClass __opClass,
            RegIndex _dest, RegIndex _gp, RegIndex _base, int64_t _imm)
        : PredMacroOp(mnem, machInst, __opClass),
          gp(_gp),      // Here I pass a immediate the index of the last active lane
          base(_base),
          imm(_imm)
    {
        // For each register, I need a LD + ST
        numMicroops = 2;

        microOps = new StaticInstPtr[numMicroops];

        // printf("Adding uOps for Store...\n");

        // Add the LD micro-op
        // Loads one out value per lane
        // static const char* dbg_mnem = "testLD";
        microOps[0] = new MicroopLdMemType<Element>(
                    mnem, machInst, _dest, gp,
                    _base, _imm);
        // printf("Added LD\n");


        // Add the ST micro-op
        // dbg_mnem = "testST";
        microOps[1] = new MicroopStMemType<float, float>(
                    mnem, machInst, _dest, gp,
                    _base, _imm);
        // printf("Added ST\n");

        // printf("MICROOPS adr: \n");
        // std::cout << microOps[0] << std::endl;
        // std::cout << microOps[1] << std::endl;
        // std::cout << microOps[2] << std::endl;

        microOps[0]->setFirstMicroop();
        microOps[numMicroops - 1]->setLastMicroop();

        for (StaticInstPtr *uop = microOps; !(*uop)->isLastMicroop(); uop++) {
            (*uop)->setDelayedCommit();
        }
    }

    Fault
    execute(ExecContext *, trace::InstRecord *) const override
    {
        panic("Execute method called when it shouldn't!");
        return NoFault;
    }

    std::string
    generateDisassembly(Addr pc,
                        const loader::SymbolTable *symtab) const override
    {
        std::stringstream ss;
        printMnemonic(ss, "", false);
        ccprintf(ss, "{");
        for (int i = 0; i < numregs; ++i) {
            // printVecReg(ss, (dest + i) % 32, true);
            if (i < numregs - 1)
                ccprintf(ss, ", ");
        }
        ccprintf(ss, "}, ");
        ccprintf(ss, "/z, [");
        printIntReg(ss, base);
        if (imm != 0) {
            ccprintf(ss, ", #%d, MUL VL", imm);
        }
        ccprintf(ss, "]");
        return ss.str();
    }
};





















template <typename Element,
         template <typename> class MicroopSetMissLane,
         template <typename> class MicroopLdMemType,
         template <typename> class MicroopDeIntrlvType,
         template <typename> class MicroopGetIdxType,
         template <typename> class MicroopDoTblType,
         template <typename> class MicroopDoMacType>
class IdxPtrLoopCus : public PredMacroOp
{
  protected:
    uint8_t numregs;
    uint8_t n_iters;

  public:
    IdxPtrLoopCus(const char* mnem, ExtMachInst machInst, OpClass __opClass,
            RegIndex _dest, RegIndex _missingLane, RegIndex _base, 
            uint8_t _numregs, uint8_t _n_iters)
        : PredMacroOp(mnem, machInst, __opClass),
          numregs(_numregs),
          n_iters(_n_iters)
    {

        uint8_t ld_imm = 0;

        // uint8_t n_microOps_per_iter = (numregs * 2) + 3;
        // numMicroops = n_microOps_per_iter * n_iters;


        uint8_t n_microOps_per_iter = (numregs * 2) + 3;
        numMicroops = 1 + (n_microOps_per_iter * n_iters);

        microOps = new StaticInstPtr[numMicroops];


        microOps[0] = new MicroopSetMissLane<Element>(
                mnem, machInst, _dest, _dest, _missingLane, CusFUsetPtrOp
            );
        // microOps[0] = new gem5::ArmISAInst::SetPtr64(machInst, _missingLane, _missingLane);

        // printf("N-ITERS = %d --> N-uOP = %d\n", n_iters, numMicroops);
        // printf("N regs = %d\n", numregs);
        // printf("N-ITERS = %d --> N-uOP = %d\n", n_iters, numMicroops);


        for(int it=0; it<n_iters; it++){
            // printf("=====  ADDING instructions for IT = %d =====\n", it);
            uint8_t base_uop_idx = 1 + (it * n_microOps_per_iter);

            // LOAD
            // printf("Adding LD from %d\n", base_uop_idx);
            for(int i=0; i<numregs; i++){
                microOps[base_uop_idx + i] = new MicroopLdMemType<Element>(
                        mnem, machInst, static_cast<RegIndex>(INTRLVREG0 + i),
                        // _base, ld_imm, _numregs, 0);
                        _base, ld_imm, _numregs, i);
            }

            // DEINTERLEAVE
            // printf("Adding DEINTER from %d\n", base_uop_idx+numregs);
            for (int i = 0; i < numregs; ++i) {
                microOps[base_uop_idx + (i + numregs)] = new MicroopDeIntrlvType<Element>(
                        mnem, machInst,
                        _numregs, i, this);
            }

            // GET IDX
            // printf("Adding GETIDX from %d\n", base_uop_idx+(numregs * 2));
            microOps[base_uop_idx + (numregs * 2)] = new MicroopGetIdxType<Element>(
                mnem, machInst, _dest, _dest, _missingLane, CusFUgetIdxsOp
            );

            // DO TBL
            // printf("Adding DOTBL from %d\n", base_uop_idx+((numregs * 2)+1));
            microOps[base_uop_idx + ((numregs * 2)+1)] = new MicroopDoTblType<Element>(
                mnem, machInst, _dest, _dest, _missingLane, CusFUtblOp
            );

            // DO MAC
            // printf("Adding DOMAC from %d\n", base_uop_idx+((numregs * 2)+2));
            microOps[base_uop_idx + ((numregs * 2)+2)] = new MicroopDoMacType<Element>(
                mnem, machInst, _dest, _dest, _missingLane, CusFUmacOp
            );

        }

        microOps[0]->setFirstMicroop();
        microOps[numMicroops - 1]->setLastMicroop();

        for (StaticInstPtr *uop = microOps; !(*uop)->isLastMicroop(); uop++) {
            (*uop)->setDelayedCommit();
        }

        // printf("Done\n");

    }

    Fault
    execute(ExecContext *, trace::InstRecord *) const override
    {
        panic("Execute method called when it shouldn't!");
        return NoFault;
    }

    // std::string
    // generateDisassembly(Addr pc,
    //                     const loader::SymbolTable *symtab) const override
    // {
    //     std::stringstream ss;
    //     printMnemonic(ss, "", false);
    //     ccprintf(ss, "{");
    //     for (int i = 0; i < numregs; ++i) {
    //         // printVecReg(ss, (dest + i) % 32, true);
    //         if (i < numregs - 1)
    //             ccprintf(ss, ", ");
    //     }
    //     ccprintf(ss, "}, ");
    //     ccprintf(ss, "/z, [");
    //     printIntReg(ss, base);
    //     if (imm != 0) {
    //         ccprintf(ss, ", #%d, MUL VL", imm);
    //     }
    //     ccprintf(ss, "]");
    //     return ss.str();
    // }
};


























template <typename Element,
         template <typename> class MicroopLdMemType,
         template <typename> class MicroopDeIntrlvType,
         template <typename> class Microop_i2ce_Compute,
         template <typename> class Microop_i2ce_Stall>
class IdxPtrLoopCus_SystemC : public PredMacroOp
{
  protected:
    uint8_t numregs;
    uint8_t n_iters;

  public:
    IdxPtrLoopCus_SystemC(const char* mnem, ExtMachInst machInst, OpClass __opClass,
            RegIndex _dest, RegIndex _gp, RegIndex _base, 
            uint8_t _numregs, uint8_t _n_iters)
        : PredMacroOp(mnem, machInst, __opClass),
          numregs(_numregs),
          n_iters(_n_iters)
    {

        uint8_t ld_imm = 0;


        uint8_t n_microOps_per_iter = (numregs * 2) + 1;
        numMicroops = (n_microOps_per_iter * n_iters) + 1;
        microOps = new StaticInstPtr[numMicroops];

        // microOps[0] = new gem5::ArmISAInst::SetPtr64(machInst, _missingLane, _missingLane);

        printf("N-ITERS = %d --> N-uOP = %d\n", n_iters, numMicroops);
        printf("N regs = %d\n", numregs);

        std::cout << "DEST : " << static_cast<RegIndex>(INTRLVREG0) << std::endl;



        for(int it=0; it<n_iters; it++){
            printf("=====  ADDING instructions for IT = %d =====\n", it);
            uint8_t base_uop_idx = (it * n_microOps_per_iter);

            // IMM makes sure we are accessing subsequent interleaved data, skipping the previous ones.
            ld_imm = (it * numregs);

            // LOAD interleaved 
            for(int i=0; i<numregs; i++){
                printf("Adding LD uOp[%d]\n", base_uop_idx + i);
                microOps[base_uop_idx + i] = new MicroopLdMemType<Element>(
                        mnem, machInst, static_cast<RegIndex>(INTRLVREG0 + i),
                        _gp, _base, ld_imm, _numregs, i);
            }

            // DEINTERLEAVE
            for (int i = 0; i < numregs; ++i) {
                printf("Adding DeInterl uOp[%d]\n", base_uop_idx + (i + numregs));
                microOps[base_uop_idx + (i + numregs)] = new MicroopDeIntrlvType<Element>(
                        mnem, machInst,
                        _dest, _numregs, i, this);
            }

            // COMPUTE 
            microOps[base_uop_idx + (numregs * 2)] = new Microop_i2ce_Compute<Element>(
                mnem, machInst, _dest, _dest, _gp, CusFUCompute_SCOp
            );  

        }

        // STALL
        microOps[(n_microOps_per_iter * n_iters)] = new Microop_i2ce_Stall<Element>(
            mnem, machInst, _dest, _dest, _gp, CusFUStall_SCOp
        );  


        microOps[0]->setFirstMicroop();
        microOps[numMicroops - 1]->setLastMicroop();

        for (StaticInstPtr *uop = microOps; !(*uop)->isLastMicroop(); uop++) {
            (*uop)->setDelayedCommit();
        }

        printf("DONE\n");

    }

    Fault
    execute(ExecContext *, trace::InstRecord *) const override
    {
        panic("Execute method called when it shouldn't!");
        return NoFault;
    }

};























template <typename Element,
         template <typename> class MicroopStMemType,
         template <typename> class MicroopIntrlvType>
class SveStStructSI : public PredMacroOp
{
  protected:
    RegIndex dest;
    RegIndex gp;
    RegIndex base;
    int64_t imm;
    uint8_t numregs;

  public:
    SveStStructSI(const char* mnem, ExtMachInst machInst, OpClass __opClass,
            RegIndex _dest, RegIndex _gp, RegIndex _base,
            int64_t _imm, uint8_t _numregs)
        : PredMacroOp(mnem, machInst, __opClass),
          dest(_dest), gp(_gp), base(_base), imm(_imm), numregs(_numregs)
    {
        numMicroops = numregs * 2;

        microOps = new StaticInstPtr[numMicroops];

        for (int i = 0; i < numregs; ++i) {
            microOps[i] = new MicroopIntrlvType<Element>(
                    mnem, machInst, static_cast<RegIndex>(INTRLVREG0 + i),
                    _dest, _numregs, i, this);
        }

        for (int i = 0; i < numregs; ++i) {
            microOps[i + numregs] = new MicroopStMemType<Element>(
                    mnem, machInst, static_cast<RegIndex>(INTRLVREG0 + i),
                    _gp, _base, _imm, _numregs, i);
        }

        microOps[0]->setFirstMicroop();
        microOps[numMicroops - 1]->setLastMicroop();

        for (StaticInstPtr *uop = microOps; !(*uop)->isLastMicroop(); uop++) {
            (*uop)->setDelayedCommit();
        }
    }

    Fault
    execute(ExecContext *, trace::InstRecord *) const override
    {
        panic("Execute method called when it shouldn't!");
        return NoFault;
    }

    std::string
    generateDisassembly(Addr pc,
                        const loader::SymbolTable *symtab) const override
    {
        std::stringstream ss;
        printMnemonic(ss, "", false);
        ccprintf(ss, "{");
        for (int i = 0; i < numregs; ++i) {
            printVecReg(ss, (dest + i) % 32, true);
            if (i < numregs - 1)
                ccprintf(ss, ", ");
        }
        ccprintf(ss, "}, ");
        printVecPredReg(ss, gp);
        ccprintf(ss, ", [");
        printIntReg(ss, base);
        if (imm != 0) {
            ccprintf(ss, ", #%d, MUL VL", imm);
        }
        ccprintf(ss, "]");
        return ss.str();
    }
};

template <typename RegElemType, typename MemElemType,
          template <typename, typename> class MicroopType,
          template <typename> class FirstFaultWritebackMicroopType>
class SveIndexedMemVI : public PredMacroOp
{
  protected:
    RegIndex dest;
    RegIndex gp;
    RegIndex base;
    uint64_t imm;

  public:
    SveIndexedMemVI(const char *mnem, ExtMachInst machInst, OpClass __opClass,
                    RegIndex _dest, RegIndex _gp, RegIndex _base,
                    uint64_t _imm, bool firstFault)
        : PredMacroOp(mnem, machInst, __opClass),
          dest(_dest), gp(_gp), base(_base), imm(_imm)
    {
        bool isLoad = (__opClass == MemReadOp);
        assert(!firstFault || isLoad);

        int num_elems = ((machInst.sveLen + 1) * 16) / sizeof(RegElemType);

        numMicroops = num_elems;
        if (isLoad) {
            if (firstFault) {
                numMicroops += 2;
            } else {
                numMicroops++;
            }
        }

        microOps = new StaticInstPtr[numMicroops];

        StaticInstPtr *uop = microOps;

        if (isLoad) {
            // The first microop of a gather load copies the source vector
            // register used for address calculation to an auxiliary register,
            // with all subsequent microops reading from the latter.  This is
            // needed to properly handle cases where the source vector
            // register is the same as the destination register
            *uop = new ArmISAInst::SveGatherLoadCpySrcVecMicroop(
                mnem, machInst, _base, this);
            uop++;
        }

        for (int i = 0; i < num_elems; i++, uop++) {
            *uop = new MicroopType<RegElemType, MemElemType>(
                mnem, machInst, __opClass, _dest, _gp,
                isLoad ? (RegIndex) VECREG_UREG0 : _base, _imm, i,
                num_elems, firstFault);
        }

        if (firstFault) {
            *uop = new FirstFaultWritebackMicroopType<RegElemType>(
                mnem, machInst, __opClass, num_elems, this);
        } else {
            --uop;
        }

        (*uop)->setLastMicroop();
        microOps[0]->setFirstMicroop();

        for (StaticInstPtr *uop = microOps; !(*uop)->isLastMicroop(); uop++) {
            (*uop)->setDelayedCommit();
        }
    }

    Fault
    execute(ExecContext *, trace::InstRecord *) const override
    {
        panic("Execute method called when it shouldn't!");
        return NoFault;
    }

    std::string
    generateDisassembly(Addr pc,
                        const loader::SymbolTable *symtab) const override
    {
        // TODO: add suffix to transfer and base registers
        std::stringstream ss;
        printMnemonic(ss, "", false);
        ccprintf(ss, "{");
        printVecReg(ss, dest, true);
        ccprintf(ss, "}, ");
        printVecPredReg(ss, gp);
        ccprintf(ss, "/z, [");
        printVecReg(ss, base, true);
        if (imm != 0) {
            ccprintf(ss, ", #%d", imm * sizeof(MemElemType));
        }
        ccprintf(ss, "]");
        return ss.str();
    }
};

template <typename RegElemType, typename MemElemType,
          template <typename, typename> class MicroopType,
          template <typename> class FirstFaultWritebackMicroopType>
class SveIndexedMemSV : public PredMacroOp
{
  protected:
    RegIndex dest;
    RegIndex gp;
    RegIndex base;
    RegIndex offset;

    bool offsetIs32;
    bool offsetIsSigned;
    bool offsetIsScaled;

  public:
    SveIndexedMemSV(const char *mnem, ExtMachInst machInst, OpClass __opClass,
                    RegIndex _dest, RegIndex _gp, RegIndex _base,
                    RegIndex _offset, bool _offsetIs32,
                    bool _offsetIsSigned, bool _offsetIsScaled,
                    bool firstFault)
        : PredMacroOp(mnem, machInst, __opClass),
          dest(_dest), gp(_gp), base(_base), offset(_offset),
          offsetIs32(_offsetIs32), offsetIsSigned(_offsetIsSigned),
          offsetIsScaled(_offsetIsScaled)
    {
        bool isLoad = (__opClass == MemReadOp);
        assert(!firstFault || isLoad);

        int num_elems = ((machInst.sveLen + 1) * 16) / sizeof(RegElemType);

        numMicroops = num_elems;
        if (isLoad) {
            if (firstFault) {
                numMicroops += 2;
            } else {
                numMicroops++;
            }
        }

        microOps = new StaticInstPtr[numMicroops];

        StaticInstPtr *uop = microOps;

        if (isLoad) {
            // The first microop of a gather load copies the source vector
            // register used for address calculation to an auxiliary register,
            // with all subsequent microops reading from the latter.  This is
            // needed to properly handle cases where the source vector
            // register is the same as the destination register
            *uop = new ArmISAInst::SveGatherLoadCpySrcVecMicroop(
                mnem, machInst, _offset, this);
            uop++;
        }

        for (int i = 0; i < num_elems; i++, uop++) {
            *uop = new MicroopType<RegElemType, MemElemType>(
                mnem, machInst, __opClass, _dest, _gp, _base,
                isLoad ? (RegIndex) VECREG_UREG0 : _offset, _offsetIs32,
                _offsetIsSigned, _offsetIsScaled, i, num_elems, firstFault);
        }

        if (firstFault) {
            *uop = new FirstFaultWritebackMicroopType<RegElemType>(
                mnem, machInst, __opClass, num_elems, this);
        } else {
            --uop;
        }

        (*uop)->setLastMicroop();
        microOps[0]->setFirstMicroop();

        for (StaticInstPtr *uop = microOps; !(*uop)->isLastMicroop(); uop++) {
            (*uop)->setDelayedCommit();
        }
    }

    Fault
    execute(ExecContext *, trace::InstRecord *) const override
    {
        panic("Execute method called when it shouldn't!");
        return NoFault;
    }

    std::string
    generateDisassembly(Addr pc,
                        const loader::SymbolTable *symtab) const override
    {
        // TODO: add suffix to transfer and base registers
        std::stringstream ss;
        printMnemonic(ss, "", false);
        ccprintf(ss, "{");
        printVecReg(ss, dest, true);
        ccprintf(ss, "}, ");
        printVecPredReg(ss, gp);
        ccprintf(ss, "/z, [");
        printIntReg(ss, base);
        ccprintf(ss, ", ");
        printVecReg(ss, offset, true);
        ccprintf(ss, "]");
        return ss.str();
    }
};

} // namespace ArmISA
} // namespace gem5

#endif  // __ARCH_ARM_SVE_MACROMEM_HH__
