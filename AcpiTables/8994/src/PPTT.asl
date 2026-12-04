/*
 * Intel ACPI Component Architecture
 * AML/ASL+ Disassembler version 20230628 (64-bit version)
 * Copyright (c) 2000 - 2023 Intel Corporation
 *
 * MSM8994 PPTT, generated from PPTT.aslc.
 *
 * ACPI Data Table [PPTT]
 *
 * Format: [HexOffset DecimalOffset ByteLength]  FieldName : FieldValue (in hex)
 */

[000h 0000 004h]                   Signature : "PPTT"    [Processor Properties Topology Table]
[004h 0004 004h]                Table Length : 0000031A
[008h 0008 001h]                    Revision : 01
[009h 0009 001h]                    Checksum : 97
[00Ah 0010 006h]                      Oem ID : "QCOM  "
[010h 0016 008h]                Oem Table ID : "QCOMEDK2"
[018h 0024 004h]                Oem Revision : 00008994
[01Ch 0028 004h]             Asl Compiler ID : "QCOM"
[020h 0032 004h]       Asl Compiler Revision : 00000002


[024h 0036 001h]               Subtable Type : 02 [ID]
[025h 0037 001h]                      Length : 1E
[026h 0038 002h]                    Reserved : 0000
[028h 0040 004h]                   Vendor ID : 4D4F4351
[02Ch 0044 008h]                   Level1 ID : 0000000000000032
[034h 0052 008h]                   Level2 ID : 00000000000000CF
[03Ch 0060 002h]              Major revision : 0000
[03Eh 0062 002h]              Minor revision : 0000
[040h 0064 002h]               Spin revision : 0000

[042h 0066 001h]               Subtable Type : 00 [Processor Hierarchy Node]
[043h 0067 001h]                      Length : 18
[044h 0068 002h]                    Reserved : 0000
[046h 0070 004h]       Flags (decoded below) : 00000001
                            Physical package : 1
                     ACPI Processor ID valid : 0
                       Processor is a thread : 0
                              Node is a leaf : 0
                    Identical Implementation : 0
[04Ah 0074 004h]                      Parent : 00000000
[04Eh 0078 004h]           ACPI Processor ID : 00000000
[052h 0082 004h]     Private Resource Number : 00000001
[056h 0086 004h]            Private Resource : 00000024

[05Ah 0090 001h]               Subtable Type : 00 [Processor Hierarchy Node]
[05Bh 0091 001h]                      Length : 18
[05Ch 0092 002h]                    Reserved : 0000
[05Eh 0094 004h]       Flags (decoded below) : 00000000
                            Physical package : 0
                     ACPI Processor ID valid : 0
                       Processor is a thread : 0
                              Node is a leaf : 0
                    Identical Implementation : 0
[062h 0098 004h]                      Parent : 00000042
[066h 0102 004h]           ACPI Processor ID : 00000000
[06Ah 0106 004h]     Private Resource Number : 00000001
[06Eh 0110 004h]            Private Resource : 0000008A

[072h 0114 001h]               Subtable Type : 00 [Processor Hierarchy Node]
[073h 0115 001h]                      Length : 18
[074h 0116 002h]                    Reserved : 0000
[076h 0118 004h]       Flags (decoded below) : 00000000
                            Physical package : 0
                     ACPI Processor ID valid : 0
                       Processor is a thread : 0
                              Node is a leaf : 0
                    Identical Implementation : 0
[07Ah 0122 004h]                      Parent : 00000042
[07Eh 0126 004h]           ACPI Processor ID : 00000000
[082h 0130 004h]     Private Resource Number : 00000001
[086h 0134 004h]            Private Resource : 000000A2

[08Ah 0138 001h]               Subtable Type : 01 [Cache Type]
[08Bh 0139 001h]                      Length : 18
[08Ch 0140 002h]                    Reserved : 0000
[08Eh 0142 004h]       Flags (decoded below) : 00000057
                                  Size valid : 1
                        Number of Sets valid : 1
                         Associativity valid : 1
                       Allocation Type valid : 0
                            Cache Type valid : 1
                          Write Policy valid : 0
                             Line Size valid : 1
                              Cache ID valid : 0
[092h 0146 004h]         Next Level of Cache : 00000000
[096h 0150 004h]                        Size : 00080000
[09Ah 0154 004h]              Number of Sets : 00000200
[09Eh 0158 001h]               Associativity : 10
[09Fh 0159 001h]                  Attributes : 08
                             Allocation Type : 0
                                  Cache Type : 2
                                Write Policy : 0
[0A0h 0160 002h]                   Line Size : 0040

[0A2h 0162 001h]               Subtable Type : 01 [Cache Type]
[0A3h 0163 001h]                      Length : 18
[0A4h 0164 002h]                    Reserved : 0000
[0A6h 0166 004h]       Flags (decoded below) : 00000057
                                  Size valid : 1
                        Number of Sets valid : 1
                         Associativity valid : 1
                       Allocation Type valid : 0
                            Cache Type valid : 1
                          Write Policy valid : 0
                             Line Size valid : 1
                              Cache ID valid : 0
[0AAh 0170 004h]         Next Level of Cache : 00000000
[0AEh 0174 004h]                        Size : 00200000
[0B2h 0178 004h]              Number of Sets : 00000800
[0B6h 0182 001h]               Associativity : 10
[0B7h 0183 001h]                  Attributes : 08
                             Allocation Type : 0
                                  Cache Type : 2
                                Write Policy : 0
[0B8h 0184 002h]                   Line Size : 0040

[0BAh 0186 001h]               Subtable Type : 00 [Processor Hierarchy Node]
[0BBh 0187 001h]                      Length : 1C
[0BCh 0188 002h]                    Reserved : 0000
[0BEh 0190 004h]       Flags (decoded below) : 00000002
                            Physical package : 0
                     ACPI Processor ID valid : 1
                       Processor is a thread : 0
                              Node is a leaf : 0
                    Identical Implementation : 0
[0C2h 0194 004h]                      Parent : 0000005A
[0C6h 0198 004h]           ACPI Processor ID : 00000000
[0CAh 0202 004h]     Private Resource Number : 00000002
[0CEh 0206 004h]            Private Resource : 000000D6
[0D2h 0210 004h]            Private Resource : 000000EE

[0D6h 0214 001h]               Subtable Type : 01 [Cache Type]
[0D7h 0215 001h]                      Length : 18
[0D8h 0216 002h]                    Reserved : 0000
[0DAh 0218 004h]       Flags (decoded below) : 00000057
                                  Size valid : 1
                        Number of Sets valid : 1
                         Associativity valid : 1
                       Allocation Type valid : 0
                            Cache Type valid : 1
                          Write Policy valid : 0
                             Line Size valid : 1
                              Cache ID valid : 0
[0DEh 0222 004h]         Next Level of Cache : 0000008A
[0E2h 0226 004h]                        Size : 00008000
[0E6h 0230 004h]              Number of Sets : 00000100
[0EAh 0234 001h]               Associativity : 02
[0EBh 0235 001h]                  Attributes : 04
                             Allocation Type : 0
                                  Cache Type : 1
                                Write Policy : 0
[0ECh 0236 002h]                   Line Size : 0040

[0EEh 0238 001h]               Subtable Type : 01 [Cache Type]
[0EFh 0239 001h]                      Length : 18
[0F0h 0240 002h]                    Reserved : 0000
[0F2h 0242 004h]       Flags (decoded below) : 00000057
                                  Size valid : 1
                        Number of Sets valid : 1
                         Associativity valid : 1
                       Allocation Type valid : 0
                            Cache Type valid : 1
                          Write Policy valid : 0
                             Line Size valid : 1
                              Cache ID valid : 0
[0F6h 0246 004h]         Next Level of Cache : 0000008A
[0FAh 0250 004h]                        Size : 00008000
[0FEh 0254 004h]              Number of Sets : 00000080
[102h 0258 001h]               Associativity : 04
[103h 0259 001h]                  Attributes : 00
                             Allocation Type : 0
                                  Cache Type : 0
                                Write Policy : 0
[104h 0260 002h]                   Line Size : 0040

[106h 0262 001h]               Subtable Type : 00 [Processor Hierarchy Node]
[107h 0263 001h]                      Length : 1C
[108h 0264 002h]                    Reserved : 0000
[10Ah 0266 004h]       Flags (decoded below) : 00000002
                            Physical package : 0
                     ACPI Processor ID valid : 1
                       Processor is a thread : 0
                              Node is a leaf : 0
                    Identical Implementation : 0
[10Eh 0270 004h]                      Parent : 0000005A
[112h 0274 004h]           ACPI Processor ID : 00000001
[116h 0278 004h]     Private Resource Number : 00000002
[11Ah 0282 004h]            Private Resource : 00000122
[11Eh 0286 004h]            Private Resource : 0000013A

[122h 0290 001h]               Subtable Type : 01 [Cache Type]
[123h 0291 001h]                      Length : 18
[124h 0292 002h]                    Reserved : 0000
[126h 0294 004h]       Flags (decoded below) : 00000057
                                  Size valid : 1
                        Number of Sets valid : 1
                         Associativity valid : 1
                       Allocation Type valid : 0
                            Cache Type valid : 1
                          Write Policy valid : 0
                             Line Size valid : 1
                              Cache ID valid : 0
[12Ah 0298 004h]         Next Level of Cache : 0000008A
[12Eh 0302 004h]                        Size : 00008000
[132h 0306 004h]              Number of Sets : 00000100
[136h 0310 001h]               Associativity : 02
[137h 0311 001h]                  Attributes : 04
                             Allocation Type : 0
                                  Cache Type : 1
                                Write Policy : 0
[138h 0312 002h]                   Line Size : 0040

[13Ah 0314 001h]               Subtable Type : 01 [Cache Type]
[13Bh 0315 001h]                      Length : 18
[13Ch 0316 002h]                    Reserved : 0000
[13Eh 0318 004h]       Flags (decoded below) : 00000057
                                  Size valid : 1
                        Number of Sets valid : 1
                         Associativity valid : 1
                       Allocation Type valid : 0
                            Cache Type valid : 1
                          Write Policy valid : 0
                             Line Size valid : 1
                              Cache ID valid : 0
[142h 0322 004h]         Next Level of Cache : 0000008A
[146h 0326 004h]                        Size : 00008000
[14Ah 0330 004h]              Number of Sets : 00000080
[14Eh 0334 001h]               Associativity : 04
[14Fh 0335 001h]                  Attributes : 00
                             Allocation Type : 0
                                  Cache Type : 0
                                Write Policy : 0
[150h 0336 002h]                   Line Size : 0040

[152h 0338 001h]               Subtable Type : 00 [Processor Hierarchy Node]
[153h 0339 001h]                      Length : 1C
[154h 0340 002h]                    Reserved : 0000
[156h 0342 004h]       Flags (decoded below) : 00000002
                            Physical package : 0
                     ACPI Processor ID valid : 1
                       Processor is a thread : 0
                              Node is a leaf : 0
                    Identical Implementation : 0
[15Ah 0346 004h]                      Parent : 0000005A
[15Eh 0350 004h]           ACPI Processor ID : 00000002
[162h 0354 004h]     Private Resource Number : 00000002
[166h 0358 004h]            Private Resource : 0000016E
[16Ah 0362 004h]            Private Resource : 00000186

[16Eh 0366 001h]               Subtable Type : 01 [Cache Type]
[16Fh 0367 001h]                      Length : 18
[170h 0368 002h]                    Reserved : 0000
[172h 0370 004h]       Flags (decoded below) : 00000057
                                  Size valid : 1
                        Number of Sets valid : 1
                         Associativity valid : 1
                       Allocation Type valid : 0
                            Cache Type valid : 1
                          Write Policy valid : 0
                             Line Size valid : 1
                              Cache ID valid : 0
[176h 0374 004h]         Next Level of Cache : 0000008A
[17Ah 0378 004h]                        Size : 00008000
[17Eh 0382 004h]              Number of Sets : 00000100
[182h 0386 001h]               Associativity : 02
[183h 0387 001h]                  Attributes : 04
                             Allocation Type : 0
                                  Cache Type : 1
                                Write Policy : 0
[184h 0388 002h]                   Line Size : 0040

[186h 0390 001h]               Subtable Type : 01 [Cache Type]
[187h 0391 001h]                      Length : 18
[188h 0392 002h]                    Reserved : 0000
[18Ah 0394 004h]       Flags (decoded below) : 00000057
                                  Size valid : 1
                        Number of Sets valid : 1
                         Associativity valid : 1
                       Allocation Type valid : 0
                            Cache Type valid : 1
                          Write Policy valid : 0
                             Line Size valid : 1
                              Cache ID valid : 0
[18Eh 0398 004h]         Next Level of Cache : 0000008A
[192h 0402 004h]                        Size : 00008000
[196h 0406 004h]              Number of Sets : 00000080
[19Ah 0410 001h]               Associativity : 04
[19Bh 0411 001h]                  Attributes : 00
                             Allocation Type : 0
                                  Cache Type : 0
                                Write Policy : 0
[19Ch 0412 002h]                   Line Size : 0040

[19Eh 0414 001h]               Subtable Type : 00 [Processor Hierarchy Node]
[19Fh 0415 001h]                      Length : 1C
[1A0h 0416 002h]                    Reserved : 0000
[1A2h 0418 004h]       Flags (decoded below) : 00000002
                            Physical package : 0
                     ACPI Processor ID valid : 1
                       Processor is a thread : 0
                              Node is a leaf : 0
                    Identical Implementation : 0
[1A6h 0422 004h]                      Parent : 0000005A
[1AAh 0426 004h]           ACPI Processor ID : 00000003
[1AEh 0430 004h]     Private Resource Number : 00000002
[1B2h 0434 004h]            Private Resource : 000001BA
[1B6h 0438 004h]            Private Resource : 000001D2

[1BAh 0442 001h]               Subtable Type : 01 [Cache Type]
[1BBh 0443 001h]                      Length : 18
[1BCh 0444 002h]                    Reserved : 0000
[1BEh 0446 004h]       Flags (decoded below) : 00000057
                                  Size valid : 1
                        Number of Sets valid : 1
                         Associativity valid : 1
                       Allocation Type valid : 0
                            Cache Type valid : 1
                          Write Policy valid : 0
                             Line Size valid : 1
                              Cache ID valid : 0
[1C2h 0450 004h]         Next Level of Cache : 0000008A
[1C6h 0454 004h]                        Size : 00008000
[1CAh 0458 004h]              Number of Sets : 00000100
[1CEh 0462 001h]               Associativity : 02
[1CFh 0463 001h]                  Attributes : 04
                             Allocation Type : 0
                                  Cache Type : 1
                                Write Policy : 0
[1D0h 0464 002h]                   Line Size : 0040

[1D2h 0466 001h]               Subtable Type : 01 [Cache Type]
[1D3h 0467 001h]                      Length : 18
[1D4h 0468 002h]                    Reserved : 0000
[1D6h 0470 004h]       Flags (decoded below) : 00000057
                                  Size valid : 1
                        Number of Sets valid : 1
                         Associativity valid : 1
                       Allocation Type valid : 0
                            Cache Type valid : 1
                          Write Policy valid : 0
                             Line Size valid : 1
                              Cache ID valid : 0
[1DAh 0474 004h]         Next Level of Cache : 0000008A
[1DEh 0478 004h]                        Size : 00008000
[1E2h 0482 004h]              Number of Sets : 00000080
[1E6h 0486 001h]               Associativity : 04
[1E7h 0487 001h]                  Attributes : 00
                             Allocation Type : 0
                                  Cache Type : 0
                                Write Policy : 0
[1E8h 0488 002h]                   Line Size : 0040

[1EAh 0490 001h]               Subtable Type : 00 [Processor Hierarchy Node]
[1EBh 0491 001h]                      Length : 1C
[1ECh 0492 002h]                    Reserved : 0000
[1EEh 0494 004h]       Flags (decoded below) : 00000002
                            Physical package : 0
                     ACPI Processor ID valid : 1
                       Processor is a thread : 0
                              Node is a leaf : 0
                    Identical Implementation : 0
[1F2h 0498 004h]                      Parent : 00000072
[1F6h 0502 004h]           ACPI Processor ID : 00000004
[1FAh 0506 004h]     Private Resource Number : 00000002
[1FEh 0510 004h]            Private Resource : 00000206
[202h 0514 004h]            Private Resource : 0000021E

[206h 0518 001h]               Subtable Type : 01 [Cache Type]
[207h 0519 001h]                      Length : 18
[208h 0520 002h]                    Reserved : 0000
[20Ah 0522 004h]       Flags (decoded below) : 00000057
                                  Size valid : 1
                        Number of Sets valid : 1
                         Associativity valid : 1
                       Allocation Type valid : 0
                            Cache Type valid : 1
                          Write Policy valid : 0
                             Line Size valid : 1
                              Cache ID valid : 0
[20Eh 0526 004h]         Next Level of Cache : 000000A2
[212h 0530 004h]                        Size : 0000C000
[216h 0534 004h]              Number of Sets : 00000100
[21Ah 0538 001h]               Associativity : 03
[21Bh 0539 001h]                  Attributes : 04
                             Allocation Type : 0
                                  Cache Type : 1
                                Write Policy : 0
[21Ch 0540 002h]                   Line Size : 0040

[21Eh 0542 001h]               Subtable Type : 01 [Cache Type]
[21Fh 0543 001h]                      Length : 18
[220h 0544 002h]                    Reserved : 0000
[222h 0546 004h]       Flags (decoded below) : 00000057
                                  Size valid : 1
                        Number of Sets valid : 1
                         Associativity valid : 1
                       Allocation Type valid : 0
                            Cache Type valid : 1
                          Write Policy valid : 0
                             Line Size valid : 1
                              Cache ID valid : 0
[226h 0550 004h]         Next Level of Cache : 000000A2
[22Ah 0554 004h]                        Size : 00008000
[22Eh 0558 004h]              Number of Sets : 00000100
[232h 0562 001h]               Associativity : 02
[233h 0563 001h]                  Attributes : 00
                             Allocation Type : 0
                                  Cache Type : 0
                                Write Policy : 0
[234h 0564 002h]                   Line Size : 0040

[236h 0566 001h]               Subtable Type : 00 [Processor Hierarchy Node]
[237h 0567 001h]                      Length : 1C
[238h 0568 002h]                    Reserved : 0000
[23Ah 0570 004h]       Flags (decoded below) : 00000002
                            Physical package : 0
                     ACPI Processor ID valid : 1
                       Processor is a thread : 0
                              Node is a leaf : 0
                    Identical Implementation : 0
[23Eh 0574 004h]                      Parent : 00000072
[242h 0578 004h]           ACPI Processor ID : 00000005
[246h 0582 004h]     Private Resource Number : 00000002
[24Ah 0586 004h]            Private Resource : 00000252
[24Eh 0590 004h]            Private Resource : 0000026A

[252h 0594 001h]               Subtable Type : 01 [Cache Type]
[253h 0595 001h]                      Length : 18
[254h 0596 002h]                    Reserved : 0000
[256h 0598 004h]       Flags (decoded below) : 00000057
                                  Size valid : 1
                        Number of Sets valid : 1
                         Associativity valid : 1
                       Allocation Type valid : 0
                            Cache Type valid : 1
                          Write Policy valid : 0
                             Line Size valid : 1
                              Cache ID valid : 0
[25Ah 0602 004h]         Next Level of Cache : 000000A2
[25Eh 0606 004h]                        Size : 0000C000
[262h 0610 004h]              Number of Sets : 00000100
[266h 0614 001h]               Associativity : 03
[267h 0615 001h]                  Attributes : 04
                             Allocation Type : 0
                                  Cache Type : 1
                                Write Policy : 0
[268h 0616 002h]                   Line Size : 0040

[26Ah 0618 001h]               Subtable Type : 01 [Cache Type]
[26Bh 0619 001h]                      Length : 18
[26Ch 0620 002h]                    Reserved : 0000
[26Eh 0622 004h]       Flags (decoded below) : 00000057
                                  Size valid : 1
                        Number of Sets valid : 1
                         Associativity valid : 1
                       Allocation Type valid : 0
                            Cache Type valid : 1
                          Write Policy valid : 0
                             Line Size valid : 1
                              Cache ID valid : 0
[272h 0626 004h]         Next Level of Cache : 000000A2
[276h 0630 004h]                        Size : 00008000
[27Ah 0634 004h]              Number of Sets : 00000100
[27Eh 0638 001h]               Associativity : 02
[27Fh 0639 001h]                  Attributes : 00
                             Allocation Type : 0
                                  Cache Type : 0
                                Write Policy : 0
[280h 0640 002h]                   Line Size : 0040

[282h 0642 001h]               Subtable Type : 00 [Processor Hierarchy Node]
[283h 0643 001h]                      Length : 1C
[284h 0644 002h]                    Reserved : 0000
[286h 0646 004h]       Flags (decoded below) : 00000002
                            Physical package : 0
                     ACPI Processor ID valid : 1
                       Processor is a thread : 0
                              Node is a leaf : 0
                    Identical Implementation : 0
[28Ah 0650 004h]                      Parent : 00000072
[28Eh 0654 004h]           ACPI Processor ID : 00000006
[292h 0658 004h]     Private Resource Number : 00000002
[296h 0662 004h]            Private Resource : 0000029E
[29Ah 0666 004h]            Private Resource : 000002B6

[29Eh 0670 001h]               Subtable Type : 01 [Cache Type]
[29Fh 0671 001h]                      Length : 18
[2A0h 0672 002h]                    Reserved : 0000
[2A2h 0674 004h]       Flags (decoded below) : 00000057
                                  Size valid : 1
                        Number of Sets valid : 1
                         Associativity valid : 1
                       Allocation Type valid : 0
                            Cache Type valid : 1
                          Write Policy valid : 0
                             Line Size valid : 1
                              Cache ID valid : 0
[2A6h 0678 004h]         Next Level of Cache : 000000A2
[2AAh 0682 004h]                        Size : 0000C000
[2AEh 0686 004h]              Number of Sets : 00000100
[2B2h 0690 001h]               Associativity : 03
[2B3h 0691 001h]                  Attributes : 04
                             Allocation Type : 0
                                  Cache Type : 1
                                Write Policy : 0
[2B4h 0692 002h]                   Line Size : 0040

[2B6h 0694 001h]               Subtable Type : 01 [Cache Type]
[2B7h 0695 001h]                      Length : 18
[2B8h 0696 002h]                    Reserved : 0000
[2BAh 0698 004h]       Flags (decoded below) : 00000057
                                  Size valid : 1
                        Number of Sets valid : 1
                         Associativity valid : 1
                       Allocation Type valid : 0
                            Cache Type valid : 1
                          Write Policy valid : 0
                             Line Size valid : 1
                              Cache ID valid : 0
[2BEh 0702 004h]         Next Level of Cache : 000000A2
[2C2h 0706 004h]                        Size : 00008000
[2C6h 0710 004h]              Number of Sets : 00000100
[2CAh 0714 001h]               Associativity : 02
[2CBh 0715 001h]                  Attributes : 00
                             Allocation Type : 0
                                  Cache Type : 0
                                Write Policy : 0
[2CCh 0716 002h]                   Line Size : 0040

[2CEh 0718 001h]               Subtable Type : 00 [Processor Hierarchy Node]
[2CFh 0719 001h]                      Length : 1C
[2D0h 0720 002h]                    Reserved : 0000
[2D2h 0722 004h]       Flags (decoded below) : 00000002
                            Physical package : 0
                     ACPI Processor ID valid : 1
                       Processor is a thread : 0
                              Node is a leaf : 0
                    Identical Implementation : 0
[2D6h 0726 004h]                      Parent : 00000072
[2DAh 0730 004h]           ACPI Processor ID : 00000007
[2DEh 0734 004h]     Private Resource Number : 00000002
[2E2h 0738 004h]            Private Resource : 000002EA
[2E6h 0742 004h]            Private Resource : 00000302

[2EAh 0746 001h]               Subtable Type : 01 [Cache Type]
[2EBh 0747 001h]                      Length : 18
[2ECh 0748 002h]                    Reserved : 0000
[2EEh 0750 004h]       Flags (decoded below) : 00000057
                                  Size valid : 1
                        Number of Sets valid : 1
                         Associativity valid : 1
                       Allocation Type valid : 0
                            Cache Type valid : 1
                          Write Policy valid : 0
                             Line Size valid : 1
                              Cache ID valid : 0
[2F2h 0754 004h]         Next Level of Cache : 000000A2
[2F6h 0758 004h]                        Size : 0000C000
[2FAh 0762 004h]              Number of Sets : 00000100
[2FEh 0766 001h]               Associativity : 03
[2FFh 0767 001h]                  Attributes : 04
                             Allocation Type : 0
                                  Cache Type : 1
                                Write Policy : 0
[300h 0768 002h]                   Line Size : 0040

[302h 0770 001h]               Subtable Type : 01 [Cache Type]
[303h 0771 001h]                      Length : 18
[304h 0772 002h]                    Reserved : 0000
[306h 0774 004h]       Flags (decoded below) : 00000057
                                  Size valid : 1
                        Number of Sets valid : 1
                         Associativity valid : 1
                       Allocation Type valid : 0
                            Cache Type valid : 1
                          Write Policy valid : 0
                             Line Size valid : 1
                              Cache ID valid : 0
[30Ah 0778 004h]         Next Level of Cache : 000000A2
[30Eh 0782 004h]                        Size : 00008000
[312h 0786 004h]              Number of Sets : 00000100
[316h 0790 001h]               Associativity : 02
[317h 0791 001h]                  Attributes : 00
                             Allocation Type : 0
                                  Cache Type : 0
                                Write Policy : 0
[318h 0792 002h]                   Line Size : 0040

Raw Table Data: Length 794 (0x31A)

    0000: 50 50 54 54 1A 03 00 00 01 97 51 43 4F 4D 20 20  // PPTT......QCOM
    0010: 51 43 4F 4D 45 44 4B 32 94 89 00 00 51 43 4F 4D  // QCOMEDK2....QCOM
    0020: 02 00 00 00 02 1E 00 00 51 43 4F 4D 32 00 00 00  // ........QCOM2...
    0030: 00 00 00 00 CF 00 00 00 00 00 00 00 00 00 00 00  // ................
    0040: 00 00 00 18 00 00 01 00 00 00 00 00 00 00 00 00  // ................
    0050: 00 00 01 00 00 00 24 00 00 00 00 18 00 00 00 00  // ......$.........
    0060: 00 00 42 00 00 00 00 00 00 00 01 00 00 00 8A 00  // ..B.............
    0070: 00 00 00 18 00 00 00 00 00 00 42 00 00 00 00 00  // ..........B.....
    0080: 00 00 01 00 00 00 A2 00 00 00 01 18 00 00 57 00  // ..............W.
    0090: 00 00 00 00 00 00 00 00 08 00 00 02 00 00 10 08  // ................
    00A0: 40 00 01 18 00 00 57 00 00 00 00 00 00 00 00 00  // @.....W.........
    00B0: 20 00 00 08 00 00 10 08 40 00 00 1C 00 00 02 00  //  .......@.......
    00C0: 00 00 5A 00 00 00 00 00 00 00 02 00 00 00 D6 00  // ..Z.............
    00D0: 00 00 EE 00 00 00 01 18 00 00 57 00 00 00 8A 00  // ..........W.....
    00E0: 00 00 00 80 00 00 00 01 00 00 02 04 40 00 01 18  // ............@...
    00F0: 00 00 57 00 00 00 8A 00 00 00 00 80 00 00 80 00  // ..W.............
    0100: 00 00 04 00 40 00 00 1C 00 00 02 00 00 00 5A 00  // ....@.........Z.
    0110: 00 00 01 00 00 00 02 00 00 00 22 01 00 00 3A 01  // .........."...:.
    0120: 00 00 01 18 00 00 57 00 00 00 8A 00 00 00 00 80  // ......W.........
    0130: 00 00 00 01 00 00 02 04 40 00 01 18 00 00 57 00  // ........@.....W.
    0140: 00 00 8A 00 00 00 00 80 00 00 80 00 00 00 04 00  // ................
    0150: 40 00 00 1C 00 00 02 00 00 00 5A 00 00 00 02 00  // @.........Z.....
    0160: 00 00 02 00 00 00 6E 01 00 00 86 01 00 00 01 18  // ......n.........
    0170: 00 00 57 00 00 00 8A 00 00 00 00 80 00 00 00 01  // ..W.............
    0180: 00 00 02 04 40 00 01 18 00 00 57 00 00 00 8A 00  // ....@.....W.....
    0190: 00 00 00 80 00 00 80 00 00 00 04 00 40 00 00 1C  // ............@...
    01A0: 00 00 02 00 00 00 5A 00 00 00 03 00 00 00 02 00  // ......Z.........
    01B0: 00 00 BA 01 00 00 D2 01 00 00 01 18 00 00 57 00  // ..............W.
    01C0: 00 00 8A 00 00 00 00 80 00 00 00 01 00 00 02 04  // ................
    01D0: 40 00 01 18 00 00 57 00 00 00 8A 00 00 00 00 80  // @.....W.........
    01E0: 00 00 80 00 00 00 04 00 40 00 00 1C 00 00 02 00  // ........@.......
    01F0: 00 00 72 00 00 00 04 00 00 00 02 00 00 00 06 02  // ..r.............
    0200: 00 00 1E 02 00 00 01 18 00 00 57 00 00 00 A2 00  // ..........W.....
    0210: 00 00 00 C0 00 00 00 01 00 00 03 04 40 00 01 18  // ............@...
    0220: 00 00 57 00 00 00 A2 00 00 00 00 80 00 00 00 01  // ..W.............
    0230: 00 00 02 00 40 00 00 1C 00 00 02 00 00 00 72 00  // ....@.........r.
    0240: 00 00 05 00 00 00 02 00 00 00 52 02 00 00 6A 02  // ..........R...j.
    0250: 00 00 01 18 00 00 57 00 00 00 A2 00 00 00 00 C0  // ......W.........
    0260: 00 00 00 01 00 00 03 04 40 00 01 18 00 00 57 00  // ........@.....W.
    0270: 00 00 A2 00 00 00 00 80 00 00 00 01 00 00 02 00  // ................
    0280: 40 00 00 1C 00 00 02 00 00 00 72 00 00 00 06 00  // @.........r.....
    0290: 00 00 02 00 00 00 9E 02 00 00 B6 02 00 00 01 18  // ................
    02A0: 00 00 57 00 00 00 A2 00 00 00 00 C0 00 00 00 01  // ..W.............
    02B0: 00 00 03 04 40 00 01 18 00 00 57 00 00 00 A2 00  // ....@.....W.....
    02C0: 00 00 00 80 00 00 00 01 00 00 02 00 40 00 00 1C  // ............@...
    02D0: 00 00 02 00 00 00 72 00 00 00 07 00 00 00 02 00  // ......r.........
    02E0: 00 00 EA 02 00 00 02 03 00 00 01 18 00 00 57 00  // ..............W.
    02F0: 00 00 A2 00 00 00 00 C0 00 00 00 01 00 00 03 04  // ................
    0300: 40 00 01 18 00 00 57 00 00 00 A2 00 00 00 00 80  // @.....W.........
    0310: 00 00 00 01 00 00 02 00 40 00                    // ........@.
