//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

External(ASL_SG_ULT_RP_NUM._ADR, MethodObj)
External(GPRW, MethodObj)
External(ASL_SG_ULT_RP_ADR)
External(\OSYS)
External(\EBAS)
External(\XBAS)
External(\HYSS)

Scope(ASL_SG_ULT_RP_NUM)
{
    OperationRegion (MSID, SystemMemory, EBAS, 0x500)
    Field(MSID, DWordAcc, Lock, Preserve)
    {
        VEID, 16,
        Offset(0x40),
        NVID, 32,
        offset(0x4c),
        ATID, 32,
        Offset(0x48B),
        , 1,
        NHDA, 1,
    }
    OperationRegion(RPCX,SystemMemory,Add(Add(\XBAS,ShiftLeft(ShiftRight(And(ASL_SG_ULT_RP_NUM._ADR(),0xFF0000),0x10),0xF)), ShiftLeft(And(ASL_SG_ULT_RP_ADR,0xF),12)),0x1000)
    Field(RPCX,AnyAcc,NoLock,Preserve)
    {
        Offset(0x4),
        CMDR,   8,
        Offset(0x4A),                   //Offset(74),
        CEDN, 1,
        Offset(0x69),                   //Offset(105),
        , 2,
        LREN, 1,
        Offset(0xA4),
        D0ST,   2,
    }
    //-----------------------------------------
    // Runtime Device Power Management - Begin
    //-----------------------------------------
    //
    // Name: PC05
    // Description: Declare a PowerResource object for RP01 slot device
    //
    PowerResource(PC05, 0, 0) {
      Name(_STA, One)
      Method(_ON, 0, Serialized) {
        If(LNotEqual(OSYS,2009)) {
         ASL_PCI_SCOPE.HGON()
         Or(CMDR, 0x07, CMDR) // Fixed Hi bytes be write to zero.
         Store(0, D0ST)	
         If(LEqual(VEID,0x10DE))
         {
           Store(HYSS, NVID)
         }
         If(LEqual(VEID,0x1002))
         {
           Store(HYSS, ATID)
         }
          Store(One, _STA)
        }
      }

      Method(_OFF, 0, Serialized) {
        If(LNotEqual(OSYS,2009)) {
          ASL_PCI_SCOPE.HGOF()
          Store(Zero, _STA)
        }
      }
    } //End of PowerResource(PC05, 0, 0)

    Name(_PR0,Package(){PC05})
    Name(_PR2,Package(){PC05})
    Name(_PR3,Package(){PC05})

    Method(_S0W, 0) { Return(4) } //D3cold is supported

    //-----------------------------------------
    // Runtime Device Power Management - End
    //-----------------------------------------

    Device(PEGP) {
      Name(_ADR, 0x00000000)
      Method(_PRW, 0) { Return(GPRW(0x69, 4)) } // can wakeup from S4 state
    }
    Device(PEGA) {
      Name(_ADR, 0x00000001)
      Method(_PRW, 0) { Return(GPRW(0x69, 4)) } // can wakeup from S4 state
    }    
}  

