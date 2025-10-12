//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************


External(\OSYS)
External(\EBAS)
External(\XBAS)
External(\HYSS)
External(\NVAF)

Scope(ASL_PEG_SCOPE) {
  OperationRegion (MSID, SystemMemory, EBAS, 0x500)
  Field(MSID, DWordAcc, Lock, Preserve)
  {
    VEID, 16,
    offset(0x40),
    NVID, 32,
    offset(0x4c),
    ATID, 32,
    Offset(0x48B),
    , 1,
    NHDA, 1,
  }
  OperationRegion(RPCX,SystemMemory,Add(Add(\XBAS,ShiftLeft(ASL_SG_H_PORT_DEV,0xF)),ShiftLeft(ASL_SG_H_PORT_FUNC,12)),0x1000)
  Field(RPCX,AnyAcc,NoLock,Preserve)
  {
    offset(0x4),
    CMDR, 8,
    offset(0x19),
    PRBN,   8,              // Primary Bus Number
    offset(0x4A),
    CEDR,   1,
    offset(0x50),   // Link control
    ASPM,   2,
        ,   2,
    LNKD,   1,
    Offset (0x69),
        ,   2,
    LREN,   1,
    offset(0xA4),
    D0ST, 2,
  }

  PowerResource(PG00, 0, 0) {
    Name(_STA, One)
    Method(_ON, 0, Serialized) {
      If(LGreater(OSYS,2009)) {
        ASL_PCI_SCOPE.PGON(ASL_SG_H_PEGNum)          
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
      If(LGreater(OSYS,2009)) {
        ASL_PCI_SCOPE.PGOF(ASL_SG_H_PEGNum)
        Store(Zero, _STA)
      }
    }
  } //End of PowerResource(PG00, 0, 0)

  Name(_PR0,Package(){PG00})
  Name(_PR2,Package(){PG00})
  Name(_PR3,Package(){PG00})

}
