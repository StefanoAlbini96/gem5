


from m5.objects.SystemC import SystemC_ScModule
from m5.params import *
from m5.SimObject import SimObject
from m5.objects.ClockedObject import ClockedObject
from m5.objects.ClockDomain import SrcClockDomain





class AccelEMUL(SimObject):
    type = "AccelEMUL"
    cxx_class = "gem5::AccelEMUL"
    cxx_header = "cpu/minor/I2CE_Cpp/accel_emul.hh"

    n_learners = Param.UInt32(2, "Number of learners")
    simd_lanes = Param.UInt32(4, "Number of lanes in accelerator SIMD registers")
