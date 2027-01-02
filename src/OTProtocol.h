/** 
 * OTProtocol
 * Author: Alex Bratchik (@abratchik)
 * 
 * OT protocol definitions and constants.
 */
#ifndef OTPROTOCOL_H
#define OTPROTOCOL_H

#include <Arduino.h>

// utility namespace
namespace OTProtocol {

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

    // OpenTherm application groups
    enum OTAppGroup : byte {
        OTAPP_GENERAL,
        OTAPP_HEAT,
        OTAPP_DWH,
        OTAPP_COOL,
        OTAPP_CH2,
        OTAPP_PUMP,
        OTAPP_VENT,
        OTAPP_SOLAR
    };

    // OpenTherm functional groups (sorted by priority from highest to lowest)
    enum OTFuncGroup : byte {
        // Maps only to OpenThermMessageID::Status (0).
        // Assumed supported by default. Requires frequent polling, highest priority
        OTF_STATUS, 
        // Control parameters of the boiler. RO/RW require polling and are high priority. Typically include
        // target setpoits for temperature, flow rate, pressure, etc.
        OTF_CONTROL,
        // Parameters representing some numeric value or a boolean indicator of a physical state,
        // like a temperature, pressure, flow rate, relative humidity, fan speed, important fault
        // flags etc. Requires polling. 
        OTF_SENSORS,    
        // Configuration parameters, included in discovery. Represent configuration settings of a master or 
        // a slave, miscellaneous information parameters like verison, product type, master/slave ID etc. 
        // Included in discovery, do not require frequent polling.
        OTF_CONFIG,
        // Statistics parameters, included in discovery. Represent various statistics like number of starts,
        // number of hours of operation, cumulative energy production etc.
        // Doesnt require polling but can  be requested by user. 
        OTF_STATS,
        // Diagnostic indicators and parameters reporting various fault information (diagnostic codes,
        // fault time etc).
        // Requires regular polling, lowest priority.
        OTF_DIAG
    };


    struct OTMessage {
        OpenThermMessageID id;
        OTEntryType type;
        OTReadWrite access;
        OTAppGroup appgrp;
        OTFuncGroup funcgrp;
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

    const OTMessage OT_MESSAGES[] PROGMEM = {
        { OpenThermMessageID::Status, FLAG8_8, RO, OTAPP_GENERAL, OTF_STATUS },
        { OpenThermMessageID::TSet, FLOAT8_8, WO, OTAPP_HEAT, OTF_CONTROL },
        { OpenThermMessageID::MConfigMMemberIDcode, FLAG8_U8, WO, OTAPP_GENERAL, OTF_CONFIG },
        { OpenThermMessageID::SConfigSMemberIDcode, FLAG8_U8, RO, OTAPP_GENERAL, OTF_CONFIG },
        { OpenThermMessageID::RemoteRequest, U8_U8, WO, OTAPP_GENERAL, OTF_CONFIG },
        { OpenThermMessageID::ASFflags, FLAG8_U8, RO, OTAPP_GENERAL, OTF_SENSORS },
        { OpenThermMessageID::RBPflags, FLAG8_8, RO, OTAPP_GENERAL, OTF_CONFIG },
        { OpenThermMessageID::CoolingControl, FLOAT8_8, WO, OTAPP_COOL, OTF_CONFIG },
        { OpenThermMessageID::TsetCH2, FLOAT8_8, WO, OTAPP_CH2, OTF_CONTROL },
        { OpenThermMessageID::TrOverride, FLOAT8_8, RO, OTAPP_HEAT, OTF_CONFIG },
        { OpenThermMessageID::TSP, U8_U8, RO, OTAPP_GENERAL, OTF_CONFIG },
        { OpenThermMessageID::TSPindexTSPvalue, U8_U8, RW, OTAPP_GENERAL, OTF_CONFIG },
        { OpenThermMessageID::FHBsize, U8_U8, RO, OTAPP_GENERAL, OTF_DIAG },
        { OpenThermMessageID::FHBindexFHBvalue, U8_U8, RO, OTAPP_GENERAL, OTF_DIAG },
        { OpenThermMessageID::MaxRelModLevelSetting, FLOAT8_8, WO, OTAPP_HEAT, OTF_CONFIG },
        { OpenThermMessageID::MaxCapacityMinModLevel, U8_U8, RO, OTAPP_HEAT, OTF_CONFIG },
        { OpenThermMessageID::TrSet, FLOAT8_8, WO, OTAPP_HEAT, OTF_CONTROL },
        { OpenThermMessageID::RelModLevel, FLOAT8_8, RO, OTAPP_HEAT, OTF_SENSORS },
        { OpenThermMessageID::CHPressure, FLOAT8_8, RO, OTAPP_HEAT, OTF_SENSORS },
        { OpenThermMessageID::DHWFlowRate, FLOAT8_8, RO, OTAPP_DWH, OTF_SENSORS },
        { OpenThermMessageID::DayTime, DAYTIME, RW, OTAPP_GENERAL, OTF_CONFIG },
        { OpenThermMessageID::Date, DATE, RW, OTAPP_GENERAL, OTF_CONFIG },
        { OpenThermMessageID::Year, U16, RW, OTAPP_GENERAL, OTF_CONFIG },
        { OpenThermMessageID::TrSetCH2, FLOAT8_8, WO, OTAPP_CH2, OTF_CONTROL },
        { OpenThermMessageID::Tr, FLOAT8_8, WO, OTAPP_HEAT, OTF_SENSORS },
        { OpenThermMessageID::Tboiler, FLOAT8_8, RO, OTAPP_HEAT, OTF_SENSORS },
        { OpenThermMessageID::Tdhw, FLOAT8_8, RO, OTAPP_DWH, OTF_SENSORS },
        { OpenThermMessageID::Toutside, FLOAT8_8, RW, OTAPP_HEAT, OTF_SENSORS },
        { OpenThermMessageID::Tret, FLOAT8_8, RO, OTAPP_HEAT, OTF_SENSORS },
        { OpenThermMessageID::Tstorage, FLOAT8_8, RO, OTAPP_SOLAR, OTF_SENSORS },
        { OpenThermMessageID::Tcollector, FLOAT8_8, RO, OTAPP_SOLAR, OTF_SENSORS },
        { OpenThermMessageID::TflowCH2, FLOAT8_8, RO, OTAPP_CH2, OTF_SENSORS },
        { OpenThermMessageID::Tdhw2, FLOAT8_8, RO, OTAPP_DWH, OTF_SENSORS },
        { OpenThermMessageID::Texhaust, S16, RO, OTAPP_HEAT, OTF_SENSORS },
        { OpenThermMessageID::TboilerHeatExchanger, FLOAT8_8, RO, OTAPP_HEAT, OTF_SENSORS },
        { OpenThermMessageID::BoilerFanSpeedSetpointAndActual, U8_U8, RO, OTAPP_HEAT, OTF_SENSORS },
        { OpenThermMessageID::FlameCurrent, FLOAT8_8, RO, OTAPP_HEAT, OTF_SENSORS },
        { OpenThermMessageID::TrCH2, FLOAT8_8, WO, OTAPP_CH2, OTF_SENSORS },
        { OpenThermMessageID::RelativeHumidity, FLOAT8_8, RW, OTAPP_HEAT, OTF_SENSORS },
        { OpenThermMessageID::TrOverride2, FLOAT8_8, RO, OTAPP_HEAT, OTF_CONFIG },
        { OpenThermMessageID::TdhwSetUBTdhwSetLB, S8_S8, RO, OTAPP_DWH, OTF_CONFIG },
        { OpenThermMessageID::MaxTSetUBMaxTSetLB, S8_S8, RO, OTAPP_HEAT, OTF_CONFIG },
        { OpenThermMessageID::TdhwSet, FLOAT8_8, RW, OTAPP_DWH, OTF_CONTROL },
        { OpenThermMessageID::MaxTSet, FLOAT8_8, RW, OTAPP_HEAT, OTF_CONFIG },
        { OpenThermMessageID::StatusVentilationHeatRecovery, FLAG8_8, RO, OTAPP_VENT, OTF_SENSORS },
        { OpenThermMessageID::Vset, U8_U8, WO, OTAPP_VENT, OTF_CONFIG },
        { OpenThermMessageID::ASFflagsOEMfaultCodeVentilationHeatRecovery, FLAG8_U8, RO, OTAPP_VENT, OTF_DIAG },
        { OpenThermMessageID::OEMDiagnosticCodeVentilationHeatRecovery, U16, RO, OTAPP_VENT, OTF_DIAG },
        { OpenThermMessageID::SConfigSMemberIDCodeVentilationHeatRecovery, FLAG8_U8, RO, OTAPP_VENT, OTF_CONFIG },
        { OpenThermMessageID::OpenThermVersionVentilationHeatRecovery, FLOAT8_8, RO, OTAPP_VENT, OTF_CONFIG },
        { OpenThermMessageID::VentilationHeatRecoveryVersion, U8_U8, RO, OTAPP_VENT, OTF_CONFIG },
        { OpenThermMessageID::RelVentLevel, U8_U8, RO, OTAPP_VENT, OTF_SENSORS },
        { OpenThermMessageID::RHexhaust, U8_U8, RW, OTAPP_VENT, OTF_SENSORS },
        { OpenThermMessageID::CO2exhaust, U16, RW, OTAPP_VENT, OTF_SENSORS },
        { OpenThermMessageID::Tsi, FLOAT8_8, RO, OTAPP_VENT, OTF_SENSORS },
        { OpenThermMessageID::Tso, FLOAT8_8, RO, OTAPP_VENT, OTF_SENSORS },
        { OpenThermMessageID::Tei, FLOAT8_8, RO, OTAPP_VENT, OTF_SENSORS },
        { OpenThermMessageID::Teo, FLOAT8_8, RO, OTAPP_VENT, OTF_SENSORS },
        { OpenThermMessageID::RPMexhaust, U16, RO, OTAPP_VENT, OTF_SENSORS },
        { OpenThermMessageID::RPMsupply, U16, RO, OTAPP_VENT, OTF_SENSORS },
        { OpenThermMessageID::RBPflagsVentilationHeatRecovery, FLAG8_8, RO, OTAPP_VENT, OTF_CONFIG },
        { OpenThermMessageID::NominalVentilationValue, U8_U8, RW, OTAPP_VENT, OTF_CONFIG },
        { OpenThermMessageID::TSPventilationHeatRecovery, U8_U8, RO, OTAPP_VENT, OTF_CONFIG },
        { OpenThermMessageID::TSPindexTSPvalueVentilationHeatRecovery, U8_U8, RW, OTAPP_VENT, OTF_CONFIG },
        { OpenThermMessageID::FHBsizeVentilationHeatRecovery, U8_U8, RO, OTAPP_VENT, OTF_DIAG },
        { OpenThermMessageID::FHBindexFHBvalueVentilationHeatRecovery, U8_U8, RW, OTAPP_VENT, OTF_DIAG },
        { OpenThermMessageID::Brand, U8_U8, RO, OTAPP_GENERAL, OTF_CONFIG },
        { OpenThermMessageID::BrandVersion, U8_U8, RO, OTAPP_GENERAL, OTF_CONFIG },
        { OpenThermMessageID::BrandSerialNumber, U8_U8, RO, OTAPP_GENERAL, OTF_CONFIG },
        { OpenThermMessageID::CoolingOperationHours, U16, RW, OTAPP_COOL, OTF_STATS },
        { OpenThermMessageID::PowerCycles, U16, RW, OTAPP_GENERAL, OTF_STATS },
        { OpenThermMessageID::RFsensorStatusInformation, SPECIAL_SPECIAL, WO, OTAPP_HEAT, OTF_SENSORS },
        { OpenThermMessageID::RemoteOverrideOperatingModeHeatingDHW, SPECIAL_SPECIAL, RW, OTAPP_GENERAL, OTF_CONFIG },
        { OpenThermMessageID::RemoteOverrideFunction, FLAG8_U8, RW, OTAPP_GENERAL, OTF_CONFIG },
        { OpenThermMessageID::StatusSolarStorage, FLAG8_8, RO, OTAPP_SOLAR, OTF_SENSORS },
        { OpenThermMessageID::ASFflagsOEMfaultCodeSolarStorage, FLAG8_U8, RO, OTAPP_SOLAR, OTF_DIAG },
        { OpenThermMessageID::SConfigSMemberIDcodeSolarStorage, FLAG8_U8, RO, OTAPP_SOLAR, OTF_CONFIG },
        { OpenThermMessageID::SolarStorageVersion, U8_U8, RO, OTAPP_SOLAR, OTF_CONFIG },
        { OpenThermMessageID::TSPSolarStorage, U8_U8, RO, OTAPP_SOLAR, OTF_CONFIG },
        { OpenThermMessageID::TSPindexTSPvalueSolarStorage, U8_U8, RW, OTAPP_SOLAR, OTF_CONFIG },
        { OpenThermMessageID::FHBsizeSolarStorage, U8_U8, RO, OTAPP_SOLAR, OTF_DIAG },
        { OpenThermMessageID::FHBindexFHBvalueSolarStorage, U8_U8, RO, OTAPP_SOLAR, OTF_DIAG },
        { OpenThermMessageID::ElectricityProducerStarts, U16, RW, OTAPP_SOLAR, OTF_STATS },
        { OpenThermMessageID::ElectricityProducerHours, U16, RW, OTAPP_SOLAR, OTF_STATS },
        { OpenThermMessageID::ElectricityProduction, U16, RO, OTAPP_SOLAR, OTF_SENSORS },
        { OpenThermMessageID::CumulativElectricityProduction, U16, RW, OTAPP_SOLAR, OTF_STATS },
        { OpenThermMessageID::UnsuccessfulBurnerStarts, U16, RW, OTAPP_HEAT, OTF_STATS },
        { OpenThermMessageID::FlameSignalTooLowNumber, U16, RW, OTAPP_HEAT, OTF_STATS },
        { OpenThermMessageID::OEMDiagnosticCode, U16, RO, OTAPP_GENERAL, OTF_DIAG },
        { OpenThermMessageID::SuccessfulBurnerStarts, U16, RW, OTAPP_HEAT, OTF_STATS },
        { OpenThermMessageID::CHPumpStarts, U16, RW, OTAPP_HEAT, OTF_STATS },
        { OpenThermMessageID::DHWPumpValveStarts, U16, RW, OTAPP_DWH, OTF_STATS },
        { OpenThermMessageID::DHWBurnerStarts, U16, RW, OTAPP_DWH, OTF_STATS },
        { OpenThermMessageID::BurnerOperationHours, U16, RW, OTAPP_HEAT, OTF_STATS },
        { OpenThermMessageID::CHPumpOperationHours, U16, RW, OTAPP_HEAT, OTF_STATS },
        { OpenThermMessageID::DHWPumpValveOperationHours, U16, RW, OTAPP_DWH, OTF_STATS },
        { OpenThermMessageID::DHWBurnerOperationHours, U16, RW, OTAPP_DWH, OTF_STATS },
        { OpenThermMessageID::OpenThermVersionMaster, FLOAT8_8, WO, OTAPP_GENERAL, OTF_CONFIG },
        { OpenThermMessageID::OpenThermVersionSlave, FLOAT8_8, RO, OTAPP_GENERAL, OTF_CONFIG },
        { OpenThermMessageID::MasterVersion, U8_U8, WO, OTAPP_GENERAL, OTF_CONFIG },
        { OpenThermMessageID::SlaveVersion, U8_U8, RO, OTAPP_GENERAL, OTF_CONFIG }
    };

    constexpr size_t OT_MESSAGES_SIZE = sizeof(OT_MESSAGES) / sizeof(OT_MESSAGES[0]);

    enum OTIDSupportStatus : uint8_t {
        // first probe pending
        OTSST_PROBE_PENDING = 0,   
        // probe in flight
        OTSST_PROBING       = 1,   
        // success (WRITE_ACK/READ_ACK/INVALID_DATA) recevied
        OTSST_SUPPORTED     = 2,  
        // UNKNOWN_DATA_ID received or all retries failed with no response 
        OTSST_UNSUPPORTED   = 3,   
    };

    uint8_t getMessageIDIndex(OpenThermMessageID id, OTMessage* message = nullptr);

    inline uint16_t toF8_8(float v)  { return (uint16_t)(v * 256.0f); };
    inline float    fromF8_8(uint16_t v) { return (v >> 8) + ((v & 0xFF) / 256.0f); };
};


#endif
