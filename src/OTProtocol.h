#ifndef OTPROTOCOL_H
#define OTPROTOCOL_H

#include <Arduino.h>

enum class OpenThermMessageID : byte
{
    Status                                       = 0, // flag8/flag8  Master and Slave Status flags.
    TSet                                         = 1, // f8.8    Control Setpoint i.e.CH water temperature Setpoint(°C)
    MConfigMMemberIDcode                         = 2, // flag8/u8  Master Configuration Flags / Master MemberID Code
    SConfigSMemberIDcode                         = 3, // flag8/u8  Slave Configuration Flags / Slave MemberID Code
    RemoteRequest                                = 4, // u8/u8     Remote Request
    ASFflags                                     = 5, // flag8/u8  Application - specific fault flags and OEM fault code
    RBPflags                                     = 6, // flag8/flag8   Remote boiler parameter transfer - enable & read / write flags
    CoolingControl                               = 7, // f8.8    Cooling control signal(%)
    TsetCH2                                      = 8, // f8.8    Control Setpoint for 2e CH circuit(°C)
    TrOverride                                   = 9, // f8.8    Remote override room Setpoint
    TSP                                         = 10, // u8/u8     Number of Transparent - Slave - Parameters supported by slave
    TSPindexTSPvalue                            = 11, // u8/u8     Index number / Value of referred - to transparent slave parameter.
    FHBsize                                     = 12, // u8/u8     Size of Fault - History - Buffer supported by slave
    FHBindexFHBvalue                            = 13, // u8/u8     Index number / Value of referred - to fault - history buffer entry.
    MaxRelModLevelSetting                       = 14, // f8.8    Maximum relative modulation level setting(%)
    MaxCapacityMinModLevel                      = 15, // u8/u8     Maximum boiler capacity(kW) / Minimum boiler modulation level(%)
    TrSet                                       = 16, // f8.8    Room Setpoint(°C)
    RelModLevel                                 = 17, // f8.8    Relative Modulation Level(%)
    CHPressure                                  = 18, // f8.8    Water pressure in CH circuit(bar)
    DHWFlowRate                                 = 19, // f8.8    Water flow rate in DHW circuit. (litres / minute)
    DayTime                                     = 20, // special/u8    Day of Week and Time of Day
    Date                                        = 21, // u8/u8     Calendar date
    Year                                        = 22, // u16     Calendar year
    TrSetCH2                                    = 23, // f8.8    Room Setpoint for 2nd CH circuit(°C)
    Tr                                          = 24, // f8.8    Room temperature(°C)
    Tboiler                                     = 25, // f8.8    Boiler flow water temperature(°C)
    Tdhw                                        = 26, // f8.8    DHW temperature(°C)
    Toutside                                    = 27, // f8.8    Outside temperature(°C)
    Tret                                        = 28, // f8.8    Return water temperature(°C)
    Tstorage                                    = 29, // f8.8    Solar storage temperature(°C)
    Tcollector                                  = 30, // f8.8    Solar collector temperature(°C)
    TflowCH2                                    = 31, // f8.8    Flow water temperature CH2 circuit(°C)
    Tdhw2                                       = 32, // f8.8    Domestic hot water temperature 2 (°C)
    Texhaust                                    = 33, // s16     Boiler exhaust temperature(°C)
    TboilerHeatExchanger                        = 34, // f8.8    Boiler heat exchanger temperature(°C)
    BoilerFanSpeedSetpointAndActual             = 35, // u8/u8     Boiler fan speed Setpoint and actual value
    FlameCurrent                                = 36, // f8.8    Electrical current through burner flame[μA]
    TrCH2                                       = 37, // f8.8    Room temperature for 2nd CH circuit(°C)
    RelativeHumidity                            = 38, // f8.8    Actual relative humidity as a percentage
    TrOverride2                                 = 39, // f8.8    Remote Override Room Setpoint 2
    TdhwSetUBTdhwSetLB                          = 48, // s8/s8     DHW Setpoint upper & lower bounds for adjustment(°C)
    MaxTSetUBMaxTSetLB                          = 49, // s8/s8     Max CH water Setpoint upper & lower bounds for adjustment(°C)
    TdhwSet                                     = 56, // f8.8    DHW Setpoint(°C) (Remote parameter 1)
    MaxTSet                                     = 57, // f8.8    Max CH water Setpoint(°C) (Remote parameters 2)
    StatusVentilationHeatRecovery               = 70, // flag8/flag8   Master and Slave Status flags ventilation / heat - recovery
    Vset                                        = 71, // -/u8  Relative ventilation position (0-100%). 0% is the minimum set ventilation and 100% is the maximum set ventilation. 
    ASFflagsOEMfaultCodeVentilationHeatRecovery = 72, // flag8/u8  Application-specific fault flags and OEM fault code ventilation / heat-recovery 
    OEMDiagnosticCodeVentilationHeatRecovery    = 73, // u16     An OEM-specific diagnostic/service code for ventilation / heat-recovery system 
    SConfigSMemberIDCodeVentilationHeatRecovery = 74, // flag8/u8  Slave Configuration Flags / Slave MemberID Code ventilation / heat-recovery 
    OpenThermVersionVentilationHeatRecovery     = 75, // f8.8    The implemented version of the OpenTherm Protocol Specification in the ventilation / heat-recovery system. 
    VentilationHeatRecoveryVersion              = 76, // u8/u8     Ventilation / heat-recovery product version number and type 
    RelVentLevel                                = 77, // -/u8  Relative ventilation (0-100%) 
    RHexhaust                                   = 78, // -/u8  Relative humidity exhaust air (0-100%) 
    CO2exhaust                                  = 79, // u16     CO2 level exhaust air (0-2000 ppm) 
    Tsi                                         = 80, // f8.8    Supply inlet temperature (°C) 
    Tso                                         = 81, // f8.8    Supply outlet temperature (°C) 
    Tei                                         = 82, // f8.8    Exhaust inlet temperature (°C) 
    Teo                                         = 83, // f8.8    Exhaust outlet temperature (°C) 
    RPMexhaust                                  = 84, // u16     Exhaust fan speed in rpm 
    RPMsupply                                   = 85, // u16     Supply fan speed in rpm 
    RBPflagsVentilationHeatRecovery             = 86, // flag8/flag8   Remote ventilation / heat-recovery parameter transfer-enable & read/write flags 
    NominalVentilationValue                     = 87, // u8/-  Nominal relative value for ventilation (0-100 %) 
    TSPventilationHeatRecovery                  = 88, // u8/u8     Number of Transparent-Slave-Parameters supported by TSP’s ventilation / heat-recovery 
    TSPindexTSPvalueVentilationHeatRecovery     = 89, // u8/u8     Index number / Value of referred-to transparent TSP’s ventilation / heat-recovery parameter. 
    FHBsizeVentilationHeatRecovery              = 90, // u8/u8     Size of Fault-History-Buffer supported by ventilation / heat-recovery 
    FHBindexFHBvalueVentilationHeatRecovery     = 91, // u8/u8     Index number / Value of referred-to fault-history buffer entry ventilation / heat-recovery 
    Brand                                       = 93, // u8/u8     Index number of the character in the text string ASCII character referenced by the above index number 
    BrandVersion                                = 94, // u8/u8     Index number of the character in the text string ASCII character referenced by the above index number 
    BrandSerialNumber                           = 95, // u8/u8     Index number of the character in the text string ASCII character referenced by the above index number 
    CoolingOperationHours                       = 96, // u16     Number of hours that the slave is in Cooling Mode. Reset by zero is optional for slave 
    PowerCycles                                 = 97, // u16     Number of Power Cycles of a slave (wake-up after Reset), Reset by zero is optional for slave 
    RFsensorStatusInformation                   = 98, // special/special   For a specific RF sensor the RF strength and battery level is written 
    RemoteOverrideOperatingModeHeatingDHW       = 99, // special/special   Operating Mode HC1, HC2/ Operating Mode DHW 
    RemoteOverrideFunction                     = 100, // flag8/-   Function of manual and program changes in master and remote room Setpoint 
    StatusSolarStorage                         = 101, // flag8/flag8   Master and Slave Status flags Solar Storage 
    ASFflagsOEMfaultCodeSolarStorage           = 102, // flag8/u8  Application-specific fault flags and OEM fault code Solar Storage 
    SConfigSMemberIDcodeSolarStorage           = 103, // flag8/u8  Slave Configuration Flags / Slave MemberID Code Solar Storage 
    SolarStorageVersion                        = 104, // u8/u8     Solar Storage product version number and type
    TSPSolarStorage                            = 105, // u8/u8     Number of Transparent - Slave - Parameters supported by TSP’s Solar Storage
    TSPindexTSPvalueSolarStorage               = 106, // u8/u8     Index number / Value of referred - to transparent TSP’s Solar Storage parameter.
    FHBsizeSolarStorage                        = 107, // u8/u8     Size of Fault - History - Buffer supported by Solar Storage
    FHBindexFHBvalueSolarStorage               = 108, // u8/u8     Index number / Value of referred - to fault - history buffer entry Solar Storage
    ElectricityProducerStarts                  = 109, // U16     Number of start of the electricity producer.
    ElectricityProducerHours                   = 110, // U16     Number of hours the electricity produces is in operation
    ElectricityProduction                      = 111, // U16     Current electricity production in Watt.
    CumulativElectricityProduction             = 112, // U16     Cumulative electricity production in KWh.
    UnsuccessfulBurnerStarts                   = 113, // u16     Number of un - successful burner starts
    FlameSignalTooLowNumber                    = 114, // u16     Number of times flame signal was too low
    OEMDiagnosticCode                          = 115, // u16     OEM - specific diagnostic / service code
    SuccessfulBurnerStarts                     = 116, // u16     Number of succesful starts burner
    CHPumpStarts                               = 117, // u16     Number of starts CH pump
    DHWPumpValveStarts                         = 118, // u16     Number of starts DHW pump / valve
    DHWBurnerStarts                            = 119, // u16     Number of starts burner during DHW mode
    BurnerOperationHours                       = 120, // u16     Number of hours that burner is in operation(i.e.flame on)
    CHPumpOperationHours                       = 121, // u16     Number of hours that CH pump has been running
    DHWPumpValveOperationHours                 = 122, // u16     Number of hours that DHW pump has been running or DHW valve has been opened
    DHWBurnerOperationHours                    = 123, // u16     Number of hours that burner is in operation during DHW mode
    OpenThermVersionMaster                     = 124, // f8.8    The implemented version of the OpenTherm Protocol Specification in the master.
    OpenThermVersionSlave                      = 125, // f8.8    The implemented version of the OpenTherm Protocol Specification in the slave.
    MasterVersion                              = 126, // u8/u8     Master product version number and type
    SlaveVersion                               = 127, // u8/u8     Slave product version number and type
};


// OT conversation data types used by the OpenTherm protocol
enum OTEntryType : byte {
    // 2 x 8 x single-bit flags
    FLAG8_8,
    // HB: 8 x single-bit flags, LB: unsigned 8-bit integer 0 .. 255
    FLAG8_U8,
    // 2 x unsigned 8-bit integer 0 .. 255
    U8_U8,
    // 2 x signed 8-bit integer -128 .. 127
    S8_S8,
    // unsigned 16-bit integer 0..65535 
    U16,
    // signed 16-bit integer -32768..32767 
    S16,
    // signed fixed point value : 1 sign bit, 7 integer bit, 8 fractional bits 
    // (two’s compliment ie. the LSB of the 16bit binary number represents 1/256th of a unit). 
    FLOAT8_8,
    // Day of Week & Time of Day
    // HB : bits 7,6,5 : day of week  (1=Monday, etc ... 0 - not defined)
    //      bits 4,3,2,1,0 : hours 
    // LB : minutes 
    DAYTIME,
    // Date 
    // HB : Month (1=January, 2=February, etc ...)
    // LB : Day of Month 
    DATE,
    // Special case. See RFsensorStatusInformation and 
    // RemoteOverrideOperatingModeHeatingDHW 
    SPECIAL_SPECIAL  
};

enum OTReadWrite : byte {
    RO=0b01, // read 
    WO=0b10, // write 
    RW=0b11  // read & write
};

enum class OTMessageType : uint8_t {
    READ_DATA = 0,
    WRITE_DATA = 1,
    INVALID_DATA = 2,
    RESERVED = 3,
    READ_ACK = 4,
    WRITE_ACK = 5,
    DATA_INVALID = 6,
    UNKNOWN_DATA_ID = 7,
    NO_RESPONSE = 0xFF
};

enum OTEntryGroup : byte {
    // Control and Status Information
    OT_CS,
    // Configuration Information
    OT_CI,
    // Remote Commands
    OT_RC,
    // Sensor values
    OT_SNS,
    // Informational data
    OT_INF,
    // Statistics and accumulated counters
    OT_STAT,
    // Remote Boiler Parameters
    OT_RBP,
    // Transparent Slave Parameters
    OT_RSP,
    // Fault History Information
    OT_FHI,
    // Ventilation heat-recovery application
    OT_CSA_VENT,
    // Solar-storage application
    OT_CSA_SOLAR

};

struct OtNameEntry {
    OpenThermMessageID id;
    OTEntryType type;
    OTEntryGroup group;
    OTReadWrite access;
    const char* name;
};

/**
 * 
 * 
 * RFsensorStatusInformation (ID=98) — RF sensor status — write
 * 
 * HB:  bits 3:0 = sensor index; 
 *      bits 7:4 = sensor type. 
 *      Types include: 
 *      room-temperature controller (0), 
 *      room-temperature sensor (1), 
 *      outside-temperature sensor (2), 
 *      undefined (15).
 * LB:  bits 1:0 = battery indication (00 none, 01 low, 10 nearly low, 11 no low battery); 
 *      bits 4:2 = signal strength (000 none, through 101 strongest). 
 *      bits 7:5 are reserved.
 * 
 * RemoteOverrideOperatingModeHeatingDHW (ID=99) — Remote override operating mode — read/write
 * HB:  bits 3:0 = DHW mode; 
 *      bit 4 = manual DHW push; 
 *      bits 7:5 reserved and set to zero.
 * LB:  bits 3:0 = HC1 mode; 
 *      bits 7:4 = HC2 mode.
 * 
 *      For both heating circuits, modes 0–6 are: 
 *      no override, 
 *      auto, 
 *      comfort, 
 *      precomfort, 
 *      reduced, protection,  
 *      off. 
 * 
 *      DHW uses the same general scheme, with anti-legionella as mode 2 and comfort as mode 3.
 */

const OtNameEntry OT_NAMES[] PROGMEM = {
    { OpenThermMessageID::Status, FLAG8_8, OT_CS, RO, "ch,hwe,cl,otc,ch2:flt,chm,hwm,flm,clm,c2m,di" },
    { OpenThermMessageID::TSet, FLOAT8_8, OT_CS, WO, "tt" },
    { OpenThermMessageID::MConfigMMemberIDcode, FLAG8_U8, OT_CI, WO, "mdhp,mctl,mclc,mdhc,mpmp,mch2:mmid" },
    { OpenThermMessageID::SConfigSMemberIDcode, FLAG8_U8, OT_CI, RO, "sdhp,sctl,sclc,sdhc,spmp,sch2:smid" },
    { OpenThermMessageID::RemoteRequest, U8_U8, OT_RC, WO, "rqid:rsid" },
    { OpenThermMessageID::ASFflags, FLAG8_U8, OT_CS, RO, "sr,lr,lp,gff,apf,wot:ofc" },
    { OpenThermMessageID::RBPflags, FLAG8_8, OT_RBP, RO, "hwte,mhte:hwwe,mhwe" },
    { OpenThermMessageID::CoolingControl, FLOAT8_8, OT_CS, WO, "cc" },
    { OpenThermMessageID::TsetCH2, FLOAT8_8, OT_CS, WO, "tt2" },
    { OpenThermMessageID::TrOverride, FLOAT8_8, OT_RBP, RO, "tror" },
    { OpenThermMessageID::TSP, U8_U8, OT_RSP, RO, "tspa:tspb" },
    { OpenThermMessageID::TSPindexTSPvalue, U8_U8, OT_RSP, RW, "tspi:tspv" },
    { OpenThermMessageID::FHBsize, U8_U8, OT_FHI, RO, "fhba:fhbb" },
    { OpenThermMessageID::FHBindexFHBvalue, U8_U8, OT_FHI, RO, "fhbi:fhbv" },
    { OpenThermMessageID::MaxRelModLevelSetting, FLOAT8_8, OT_CI, WO, "mxmod" },
    { OpenThermMessageID::MaxCapacityMinModLevel, U8_U8, OT_CI, RO, "mxcap:mnmod" },
    { OpenThermMessageID::TrSet, FLOAT8_8, OT_CS, WO, "trset" },
    { OpenThermMessageID::RelModLevel, FLOAT8_8, OT_SNS, RO, "rmodl" },
    { OpenThermMessageID::CHPressure, FLOAT8_8, OT_SNS, RO, "chprs" },
    { OpenThermMessageID::DHWFlowRate, FLOAT8_8, OT_SNS, RO, "dhwfr" },
    { OpenThermMessageID::DayTime, DAYTIME, OT_INF, RW, "dtime" },
    { OpenThermMessageID::Date, DATE, OT_INF, RW, "date" },
    { OpenThermMessageID::Year, U16, OT_INF, RW, "year" },
    { OpenThermMessageID::TrSetCH2, FLOAT8_8, OT_CS, WO, "tr2s" },
    { OpenThermMessageID::Tr, FLOAT8_8, OT_CS, WO, "roomt" },
    { OpenThermMessageID::Tboiler, FLOAT8_8, OT_CS, RO, "boilt" },
    { OpenThermMessageID::Tdhw, FLOAT8_8, OT_SNS, RO, "dhwt" },
    { OpenThermMessageID::Toutside, FLOAT8_8, OT_SNS, RW, "outt" },
    { OpenThermMessageID::Tret, FLOAT8_8, OT_SNS, RO, "rett" },
    { OpenThermMessageID::Tstorage, FLOAT8_8, OT_SNS, RO, "solst" },
    { OpenThermMessageID::Tcollector, FLOAT8_8, OT_SNS, RO, "solct" },
    { OpenThermMessageID::TflowCH2, FLOAT8_8, OT_SNS, RO, "flow2" },
    { OpenThermMessageID::Tdhw2, FLOAT8_8, OT_SNS, RO, "dhw2t" },
    { OpenThermMessageID::Texhaust, S16, OT_SNS, RO, "exht" },
    { OpenThermMessageID::TboilerHeatExchanger, FLOAT8_8, OT_SNS, RO, "hexht" },
    { OpenThermMessageID::BoilerFanSpeedSetpointAndActual, U8_U8, OT_SNS, RO, "fansp:fanac" },
    { OpenThermMessageID::FlameCurrent, FLOAT8_8, OT_SNS, RO, "flcur" },
    { OpenThermMessageID::TrCH2, FLOAT8_8, OT_CS, WO, "room2" },
    { OpenThermMessageID::RelativeHumidity, FLOAT8_8, OT_SNS, RW, "humid" },
    { OpenThermMessageID::TrOverride2, FLOAT8_8, OT_RBP, RO, "tror2" },
    { OpenThermMessageID::TdhwSetUBTdhwSetLB, S8_S8, OT_CI, RO, "dhwub:dhwlb" },
    { OpenThermMessageID::MaxTSetUBMaxTSetLB, S8_S8, OT_CI, RO, "chub:chlb" },
    { OpenThermMessageID::TdhwSet, FLOAT8_8, OT_CS, RW, "dhwsp" },
    { OpenThermMessageID::MaxTSet, FLOAT8_8, OT_CI, RW, "chmax" },
    { OpenThermMessageID::StatusVentilationHeatRecovery, FLAG8_8, OT_CSA_VENT, RO, "mven,mbyp,mbys,mfre:vflt,vmod,vbys,vbyp,vfre,vdiag" },
    { OpenThermMessageID::Vset, U8_U8, OT_CSA_VENT, WO, ":ventp" },
    { OpenThermMessageID::ASFflagsOEMfaultCodeVentilationHeatRecovery, FLAG8_U8, OT_CSA_VENT, RO, "vsrv,vlrs,vlwp,vgfl,vapr,vwot:vfcd" },
    { OpenThermMessageID::OEMDiagnosticCodeVentilationHeatRecovery, U16, OT_CSA_VENT, RO, "vhocd" },
    { OpenThermMessageID::SConfigSMemberIDCodeVentilationHeatRecovery, FLAG8_U8, OT_CSA_VENT, RO, "vhdw,vctl,vclc,vhdc,vpmp,vch2:vhid" },
    { OpenThermMessageID::OpenThermVersionVentilationHeatRecovery, FLOAT8_8, OT_CSA_VENT, RO, "vhver" },
    { OpenThermMessageID::VentilationHeatRecoveryVersion, U8_U8, OT_CSA_VENT, RO, "vhpr:vhpt" },
    { OpenThermMessageID::RelVentLevel, U8_U8, OT_SNS, RO, ":vlevl" },
    { OpenThermMessageID::RHexhaust, U8_U8, OT_CSA_VENT, RW, ":vhum" },
    { OpenThermMessageID::CO2exhaust, U16, OT_CSA_VENT, RW, "co2ex" },
    { OpenThermMessageID::Tsi, FLOAT8_8, OT_SNS, RO, "tsin" },
    { OpenThermMessageID::Tso, FLOAT8_8, OT_SNS, RO, "tsout" },
    { OpenThermMessageID::Tei, FLOAT8_8, OT_SNS, RO, "tein" },
    { OpenThermMessageID::Teo, FLOAT8_8, OT_SNS, RO, "teout" },
    { OpenThermMessageID::RPMexhaust, U16, OT_SNS, RO, "rpmex" },
    { OpenThermMessageID::RPMsupply, U16, OT_SNS, RO, "rpmsu" },
    { OpenThermMessageID::RBPflagsVentilationHeatRecovery, FLAG8_8, OT_CSA_VENT, RO, "vhtr,vhte:vhwr,vhwe" },
    { OpenThermMessageID::NominalVentilationValue, U8_U8, OT_CSA_VENT, RW, "vnom:" },
    { OpenThermMessageID::TSPventilationHeatRecovery, U8_U8, OT_CSA_VENT, RO, "vtspa:vtspb" },
    { OpenThermMessageID::TSPindexTSPvalueVentilationHeatRecovery, U8_U8, OT_CSA_VENT, RW, "vtspi:vtspv" },
    { OpenThermMessageID::FHBsizeVentilationHeatRecovery, U8_U8, OT_CSA_VENT, RO, "vfhba:vfhbb" },
    { OpenThermMessageID::FHBindexFHBvalueVentilationHeatRecovery, U8_U8, OT_CSA_VENT, RW, "vfhbi:vfhbv" },
    { OpenThermMessageID::Brand, U8_U8, OT_INF, RO, "bidx:bchr" },
    { OpenThermMessageID::BrandVersion, U8_U8, OT_INF, RO, "vidx:vchr" },
    { OpenThermMessageID::BrandSerialNumber, U8_U8, OT_INF, RO, "sidx:schr" },
    { OpenThermMessageID::CoolingOperationHours, U16, OT_STAT, RW, "coolh" },
    { OpenThermMessageID::PowerCycles, U16, OT_STAT, RW, "pcyc" },
    { OpenThermMessageID::RFsensorStatusInformation, SPECIAL_SPECIAL, OT_RC, WO, "rfsig:rfbat" },
    { OpenThermMessageID::RemoteOverrideOperatingModeHeatingDHW, SPECIAL_SPECIAL, OT_RC, RW, "hcmod:dhmod" },
    { OpenThermMessageID::RemoteOverrideFunction, FLAG8_U8, OT_RC, RW, "manu,prog:" },
    { OpenThermMessageID::StatusSolarStorage, FLAG8_8, OT_CSA_SOLAR, RO, "ssm0,ssm1,ssm2,ssm3,ssm4,ssm5,ssm6,ssm7:sss0,sss1,sss2,sss3,sss4,sss5,sss6,sss7" },
    { OpenThermMessageID::ASFflagsOEMfaultCodeSolarStorage, FLAG8_U8, OT_CSA_SOLAR, RO, "ssrv,slrs,slwp,sgfl,sapr,swot:sofc" },
    { OpenThermMessageID::SConfigSMemberIDcodeSolarStorage, FLAG8_U8, OT_CSA_SOLAR, RO, "ssdh,ssct,sscl,ssdc,sspm,ssch:ssid" },
    { OpenThermMessageID::SolarStorageVersion, U8_U8, OT_CSA_SOLAR, RO, "ssver:sstyp" },
    { OpenThermMessageID::TSPSolarStorage, U8_U8, OT_CSA_SOLAR, RO, "sstpa:sstpb" },
    { OpenThermMessageID::TSPindexTSPvalueSolarStorage, U8_U8, OT_CSA_SOLAR, RW, "sstpi:sstpv" },
    { OpenThermMessageID::FHBsizeSolarStorage, U8_U8, OT_CSA_SOLAR, RO, "ssfha:ssfhb" },
    { OpenThermMessageID::FHBindexFHBvalueSolarStorage, U8_U8, OT_CSA_SOLAR, RO, "ssfhi:ssfhv" },
    { OpenThermMessageID::ElectricityProducerStarts, U16, OT_STAT, RW, "epstr" },
    { OpenThermMessageID::ElectricityProducerHours, U16, OT_STAT, RW, "ephrs" },
    { OpenThermMessageID::ElectricityProduction, U16, OT_SNS, RO, "epwat" },
    { OpenThermMessageID::CumulativElectricityProduction, U16, OT_STAT, RW, "epkwh" },
    { OpenThermMessageID::UnsuccessfulBurnerStarts, U16, OT_STAT, RW, "ubstr" },
    { OpenThermMessageID::FlameSignalTooLowNumber, U16, OT_STAT, RW, "flsig" },
    { OpenThermMessageID::OEMDiagnosticCode, U16, OT_INF, RO, "oemdc" },
    { OpenThermMessageID::SuccessfulBurnerStarts, U16, OT_STAT, RW, "sbstr" },
    { OpenThermMessageID::CHPumpStarts, U16, OT_STAT, RW, "chpst" },
    { OpenThermMessageID::DHWPumpValveStarts, U16, OT_STAT, RW, "dhpst" },
    { OpenThermMessageID::DHWBurnerStarts, U16, OT_STAT, RW, "dhbst" },
    { OpenThermMessageID::BurnerOperationHours, U16, OT_STAT, RW, "burnh" },
    { OpenThermMessageID::CHPumpOperationHours, U16, OT_STAT, RW, "chpoh" },
    { OpenThermMessageID::DHWPumpValveOperationHours, U16, OT_STAT, RW, "dhpoh" },
    { OpenThermMessageID::DHWBurnerOperationHours, U16, OT_STAT, RW, "dhboh" },
    { OpenThermMessageID::OpenThermVersionMaster, FLOAT8_8, OT_INF, WO, "otvm" },
    { OpenThermMessageID::OpenThermVersionSlave, FLOAT8_8, OT_INF, RO, "otvs" },
    { OpenThermMessageID::MasterVersion, U8_U8, OT_INF, WO, "mver:mtyp" },
    { OpenThermMessageID::SlaveVersion, U8_U8, OT_INF, RO, "sver:styp" }
};




#endif
