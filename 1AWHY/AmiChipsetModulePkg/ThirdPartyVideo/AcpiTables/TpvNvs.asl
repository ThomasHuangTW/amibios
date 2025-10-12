//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

  OperationRegion(TPNV,SystemMemory, 0xFFFF0000,0xAA55)
  Field(TPNV,AnyAcc,Lock,Preserve)
  {  
  MXD1, 32, // Offset(0),     DID1 Mux Setting
  MXD2, 32, // Offset(4),     DID2 Mux Setting
  MXD3, 32, // Offset(8),     DID3 Mux Setting
  MXD4, 32, // Offset(12),   DID4 Mux Setting
  MXD5, 32, // Offset(16),   DID5 Mux Setting
  MXD6, 32, // Offset(20),   DID6 Mux Setting
  MXD7, 32, // Offset(24),   DID7 Mux Setting
  MXD8, 32, // Offset(28),   DID8 Mux Setting
  EBAS, 32, // Offset(32),   Endpoint PCIe Base Address
  DGVS, 32, // Offset(36),   dGPU Vbios Size
  DGVB, 32, // Offset(40),   dGPU Vbios Base Address
  HYSS, 32, // Offset(44),   dGPU SSID for MSHyBrid restore
  NVAF, 8,  // Offset(48),   Flag for judging enable/disable NVIDIA HD audio bit
  DEID, 16,  // Offset(49),   Device ID of dGPU
  DPMF, 8,  // Offset(51),   Get Display Mode Flag
  SDMF, 8,  // Offset(52),   Set Display Mode Flag
  CHPV, 8,  // Offset(53),   CPU Highest Performance Value
  }