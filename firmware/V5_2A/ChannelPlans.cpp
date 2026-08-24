#include "ChannelPlans.h"
#include "FirmwareConfig.h"
#include "Formatting.h"
#include "RfSystems.h"
#include <cstring>

static_assert(
  ChannelEntry("TEST", 591250, +5500, RfSystem::G, "User Band").Band == ChannelBand::User,
  "ChannelEntry custom-band constructor must select ChannelBand::User"
);

constexpr char CHANNEL_PLAN_BG_MENU_NAME[] =
  "CCIR B/G";

constexpr char CHANNEL_PLAN_BG_TITLE[] =
  "CCIR B/G Channel List";

constexpr char CHANNEL_PLAN_BG_INITIAL_CHANNEL[] =
  "E36";

constexpr ChannelEntry CHANNELS_BG[] = {
  // VHF Band I: E1...E4 plus historical E2A
  { "E1",   41250, +5500, RfSystem::B, ChannelBand::VhfI },
  { "E2",   48250, +5500, RfSystem::B, ChannelBand::VhfI },

  // Historical E2A special channel, 49.750 MHz vision carrier.
  // Reminiscence to ORF Jauerling transmission tower:
  // https://de.wikipedia.org/wiki/Sender_Jauerling#Analoges_Fernsehen_(PAL)
  { "E2A",   49750, +5500, RfSystem::B, ChannelBand::VhfI },
  { "E3",   55250, +5500, RfSystem::B, ChannelBand::VhfI },
  { "E4",   62250, +5500, RfSystem::B, ChannelBand::VhfI },

  // Lower special channel range (USB): S1...S10
  { "S1",  105250, +5500, RfSystem::B, ChannelBand::Usb },
  { "S2",  112250, +5500, RfSystem::B, ChannelBand::Usb },
  { "S3",  119250, +5500, RfSystem::B, ChannelBand::Usb },
  { "S4",  126250, +5500, RfSystem::B, ChannelBand::Usb },
  { "S5",  133250, +5500, RfSystem::B, ChannelBand::Usb },
  { "S6",  140250, +5500, RfSystem::B, ChannelBand::Usb },
  { "S7",  147250, +5500, RfSystem::B, ChannelBand::Usb },
  { "S8",  154250, +5500, RfSystem::B, ChannelBand::Usb },
  { "S9",  161250, +5500, RfSystem::B, ChannelBand::Usb },
  { "S10",  168250, +5500, RfSystem::B, ChannelBand::Usb },

  // VHF Band III: E5...E12
  { "E5",  175250, +5500, RfSystem::B, ChannelBand::VhfIII },
  { "E6",  182250, +5500, RfSystem::B, ChannelBand::VhfIII },
  { "E7",  189250, +5500, RfSystem::B, ChannelBand::VhfIII },
  { "E8",  196250, +5500, RfSystem::B, ChannelBand::VhfIII },
  { "E9",  203250, +5500, RfSystem::B, ChannelBand::VhfIII },
  { "E10",  210250, +5500, RfSystem::B, ChannelBand::VhfIII },
  { "E11",  217250, +5500, RfSystem::B, ChannelBand::VhfIII },
  { "E12",  224250, +5500, RfSystem::B, ChannelBand::VhfIII },

  // Upper special channel range (OSB): S11...S20
  { "S11",  231250, +5500, RfSystem::B, ChannelBand::Osb },
  { "S12",  238250, +5500, RfSystem::B, ChannelBand::Osb },
  { "S13",  245250, +5500, RfSystem::B, ChannelBand::Osb },
  { "S14",  252250, +5500, RfSystem::B, ChannelBand::Osb },
  { "S15",  259250, +5500, RfSystem::B, ChannelBand::Osb },
  { "S16",  266250, +5500, RfSystem::B, ChannelBand::Osb },
  { "S17",  273250, +5500, RfSystem::B, ChannelBand::Osb },
  { "S18",  280250, +5500, RfSystem::B, ChannelBand::Osb },
  { "S19",  287250, +5500, RfSystem::B, ChannelBand::Osb },
  { "S20",  294250, +5500, RfSystem::B, ChannelBand::Osb },

  // Extended special channel range (ESB): S21...S41
  { "S21",  303250, +5500, RfSystem::G, ChannelBand::Esb },
  { "S22",  311250, +5500, RfSystem::G, ChannelBand::Esb },
  { "S23",  319250, +5500, RfSystem::G, ChannelBand::Esb },
  { "S24",  327250, +5500, RfSystem::G, ChannelBand::Esb },
  { "S25",  335250, +5500, RfSystem::G, ChannelBand::Esb },
  { "S26",  343250, +5500, RfSystem::G, ChannelBand::Esb },
  { "S27",  351250, +5500, RfSystem::G, ChannelBand::Esb },
  { "S28",  359250, +5500, RfSystem::G, ChannelBand::Esb },
  { "S29",  367250, +5500, RfSystem::G, ChannelBand::Esb },
  { "S30",  375250, +5500, RfSystem::G, ChannelBand::Esb },
  { "S31",  383250, +5500, RfSystem::G, ChannelBand::Esb },
  { "S32",  391250, +5500, RfSystem::G, ChannelBand::Esb },
  { "S33",  399250, +5500, RfSystem::G, ChannelBand::Esb },
  { "S34",  407250, +5500, RfSystem::G, ChannelBand::Esb },
  { "S35",  415250, +5500, RfSystem::G, ChannelBand::Esb },
  { "S36",  423250, +5500, RfSystem::G, ChannelBand::Esb },
  { "S37",  431250, +5500, RfSystem::G, ChannelBand::Esb },
  { "S38",  439250, +5500, RfSystem::G, ChannelBand::Esb },
  { "S39",  447250, +5500, RfSystem::G, ChannelBand::Esb },
  { "S40",  455250, +5500, RfSystem::G, ChannelBand::Esb },
  { "S41",  463250, +5500, RfSystem::G, ChannelBand::Esb },

  // UHF Band IV: E21...E34
  { "E21",  471250, +5500, RfSystem::G, ChannelBand::UhfIV },
  { "E22",  479250, +5500, RfSystem::G, ChannelBand::UhfIV },
  { "E23",  487250, +5500, RfSystem::G, ChannelBand::UhfIV },
  { "E24",  495250, +5500, RfSystem::G, ChannelBand::UhfIV },
  { "E25",  503250, +5500, RfSystem::G, ChannelBand::UhfIV },
  { "E26",  511250, +5500, RfSystem::G, ChannelBand::UhfIV },
  { "E27",  519250, +5500, RfSystem::G, ChannelBand::UhfIV },
  { "E28",  527250, +5500, RfSystem::G, ChannelBand::UhfIV },
  { "E29",  535250, +5500, RfSystem::G, ChannelBand::UhfIV },
  { "E30",  543250, +5500, RfSystem::G, ChannelBand::UhfIV },
  { "E31",  551250, +5500, RfSystem::G, ChannelBand::UhfIV },
  { "E32",  559250, +5500, RfSystem::G, ChannelBand::UhfIV },
  { "E33",  567250, +5500, RfSystem::G, ChannelBand::UhfIV },
  { "E34",  575250, +5500, RfSystem::G, ChannelBand::UhfIV },

  // UHF Band V: E35...E69
  { "E35",  583250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E36",  591250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E37",  599250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E38",  607250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E39",  615250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E40",  623250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E41",  631250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E42",  639250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E43",  647250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E44",  655250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E45",  663250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E46",  671250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E47",  679250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E48",  687250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E49",  695250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E50",  703250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E51",  711250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E52",  719250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E53",  727250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E54",  735250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E55",  743250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E56",  751250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E57",  759250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E58",  767250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E59",  775250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E60",  783250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E61",  791250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E62",  799250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E63",  807250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E64",  815250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E65",  823250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E66",  831250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E67",  839250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E68",  847250, +5500, RfSystem::G, ChannelBand::UhfV },
  { "E69",  855250, +5500, RfSystem::G, ChannelBand::UhfV },

  // Experimental extension above UHF Band V: E70...E81
  { "E70",  863250, +5500, RfSystem::G, ChannelBand::UhfExtended },
  { "E71",  871250, +5500, RfSystem::G, ChannelBand::UhfExtended },
  { "E72",  879250, +5500, RfSystem::G, ChannelBand::UhfExtended },
  { "E73",  887250, +5500, RfSystem::G, ChannelBand::UhfExtended },
  { "E74",  895250, +5500, RfSystem::G, ChannelBand::UhfExtended },
  { "E75",  903250, +5500, RfSystem::G, ChannelBand::UhfExtended },
  { "E76",  911250, +5500, RfSystem::G, ChannelBand::UhfExtended },
  { "E77",  919250, +5500, RfSystem::G, ChannelBand::UhfExtended },
  { "E78",  927250, +5500, RfSystem::G, ChannelBand::UhfExtended },
  { "E79",  935250, +5500, RfSystem::G, ChannelBand::UhfExtended },
  { "E80",  943250, +5500, RfSystem::G, ChannelBand::UhfExtended },
  { "E81",  951250, +5500, RfSystem::G, ChannelBand::UhfExtended },
};

constexpr uint16_t CHANNELS_BG_COUNT =
  static_cast<uint16_t>(sizeof(CHANNELS_BG) / sizeof(CHANNELS_BG[0]));

constexpr ChannelPlan CHANNEL_PLAN_BG = {
  CHANNEL_PLAN_BG_MENU_NAME,
  CHANNEL_PLAN_BG_TITLE,
  CHANNELS_BG,
  CHANNELS_BG_COUNT,
  CHANNEL_PLAN_BG_INITIAL_CHANNEL
};

// ------------------------------------------------------------
// Plan 2: OIRT / Eastern European System D/K
// ------------------------------------------------------------
//
// The terrestrial R-channel raster is supplemented by the historical Polish
// cable special channels S1...S38 ("Pasmo kablowe").  Their 6.5 MHz sound
// carrier offset remains part of the D/K channel entries, just like the R
// channels.
//
// Reference tables used while preparing this list:
//   https://en.wikipedia.org/wiki/Television_channel_frequencies
//   https://pl.wikipedia.org/wiki/Telewizja_kablowa#Sygna%C5%82
//   https://search.itu.int/history/HistoryDigitalCollectionDocLibrary/4.129.43.en.100.pdf

constexpr char CHANNEL_PLAN_OIRT_MENU_NAME[] =
  "OIRT D/K";

constexpr char CHANNEL_PLAN_OIRT_TITLE[] =
  "OIRT D/K Channel List";

constexpr char CHANNEL_PLAN_OIRT_INITIAL_CHANNEL[] =
  "R36";

constexpr ChannelEntry CHANNELS_OIRT[] = {
  // VHF Band I: R1...R2
  { "R1",   49750, +6500, RfSystem::D, ChannelBand::VhfI },
  { "R2",   59250, +6500, RfSystem::D, ChannelBand::VhfI },

  // OIRT VHF Band II: R3...R5
  { "R3",   77250, +6500, RfSystem::D, ChannelBand::VhfII },
  { "R4",   85250, +6500, RfSystem::D, ChannelBand::VhfII },
  { "R5",   93250, +6500, RfSystem::D, ChannelBand::VhfII },

  // Polish cable band 1 (Pasmo kablowe 1): S1...S8
  { "S1",  111250, +6500, RfSystem::D, ChannelBand::Usb },
  { "S2",  119250, +6500, RfSystem::D, ChannelBand::Usb },
  { "S3",  127250, +6500, RfSystem::D, ChannelBand::Usb },
  { "S4",  135250, +6500, RfSystem::D, ChannelBand::Usb },
  { "S5",  143250, +6500, RfSystem::D, ChannelBand::Usb },
  { "S6",  151250, +6500, RfSystem::D, ChannelBand::Usb },
  { "S7",  159250, +6500, RfSystem::D, ChannelBand::Usb },
  { "S8",  167250, +6500, RfSystem::D, ChannelBand::Usb },

  // Historical special channel 6A, explicitly marked "System D only".
  // ITU RRC-06 Final Acts, Annex 2, Appendix 3.1, Table A.3.1-10:
  // Analogue TV System D in Band III.
  // Channel 173...181 MHz, vision 174.250 MHz, sound 180.750 MHz.
  // https://search.itu.int/history/HistoryDigitalCollectionDocLibrary/4.129.43.en.100.pdf
  { "6A",  174250, +6500, RfSystem::D, ChannelBand::VhfIII },

  // VHF Band III: R6...R12
  { "R6",  175250, +6500, RfSystem::D, ChannelBand::VhfIII },
  { "R7",  183250, +6500, RfSystem::D, ChannelBand::VhfIII },
  { "R8",  191250, +6500, RfSystem::D, ChannelBand::VhfIII },
  { "R9",  199250, +6500, RfSystem::D, ChannelBand::VhfIII },
  { "R10",  207250, +6500, RfSystem::D, ChannelBand::VhfIII },
  { "R11",  215250, +6500, RfSystem::D, ChannelBand::VhfIII },
  { "R12",  223250, +6500, RfSystem::D, ChannelBand::VhfIII },

  // Polish cable band 2 (Pasmo kablowe 2): S9...S38
  { "S9",  231250, +6500, RfSystem::D, ChannelBand::Osb },
  { "S10",  239250, +6500, RfSystem::D, ChannelBand::Osb },
  { "S11",  247250, +6500, RfSystem::D, ChannelBand::Osb },
  { "S12",  255250, +6500, RfSystem::D, ChannelBand::Osb },
  { "S13",  263250, +6500, RfSystem::D, ChannelBand::Osb },
  { "S14",  271250, +6500, RfSystem::D, ChannelBand::Osb },
  { "S15",  279250, +6500, RfSystem::D, ChannelBand::Osb },
  { "S16",  287250, +6500, RfSystem::D, ChannelBand::Osb },
  { "S17",  295250, +6500, RfSystem::D, ChannelBand::Osb },
  { "S18",  303250, +6500, RfSystem::D, ChannelBand::Esb },
  { "S19",  311250, +6500, RfSystem::D, ChannelBand::Esb },
  { "S20",  319250, +6500, RfSystem::D, ChannelBand::Esb },
  { "S21",  327250, +6500, RfSystem::D, ChannelBand::Esb },
  { "S22",  335250, +6500, RfSystem::D, ChannelBand::Esb },
  { "S23",  343250, +6500, RfSystem::D, ChannelBand::Esb },
  { "S24",  351250, +6500, RfSystem::D, ChannelBand::Esb },
  { "S25",  359250, +6500, RfSystem::D, ChannelBand::Esb },
  { "S26",  367250, +6500, RfSystem::D, ChannelBand::Esb },
  { "S27",  375250, +6500, RfSystem::D, ChannelBand::Esb },
  { "S28",  383250, +6500, RfSystem::D, ChannelBand::Esb },
  { "S29",  391250, +6500, RfSystem::D, ChannelBand::Esb },
  { "S30",  399250, +6500, RfSystem::D, ChannelBand::Esb },
  { "S31",  407250, +6500, RfSystem::D, ChannelBand::Esb },
  { "S32",  415250, +6500, RfSystem::D, ChannelBand::Esb },
  { "S33",  423250, +6500, RfSystem::D, ChannelBand::Esb },
  { "S34",  431250, +6500, RfSystem::D, ChannelBand::Esb },
  { "S35",  439250, +6500, RfSystem::D, ChannelBand::Esb },
  { "S36",  447250, +6500, RfSystem::D, ChannelBand::Esb },
  { "S37",  455250, +6500, RfSystem::D, ChannelBand::Esb },
  { "S38",  463250, +6500, RfSystem::D, ChannelBand::Esb },

  // UHF Band IV: R21...R34
  { "R21",  471250, +6500, RfSystem::K, ChannelBand::UhfIV },
  { "R22",  479250, +6500, RfSystem::K, ChannelBand::UhfIV },
  { "R23",  487250, +6500, RfSystem::K, ChannelBand::UhfIV },
  { "R24",  495250, +6500, RfSystem::K, ChannelBand::UhfIV },
  { "R25",  503250, +6500, RfSystem::K, ChannelBand::UhfIV },
  { "R26",  511250, +6500, RfSystem::K, ChannelBand::UhfIV },
  { "R27",  519250, +6500, RfSystem::K, ChannelBand::UhfIV },
  { "R28",  527250, +6500, RfSystem::K, ChannelBand::UhfIV },
  { "R29",  535250, +6500, RfSystem::K, ChannelBand::UhfIV },
  { "R30",  543250, +6500, RfSystem::K, ChannelBand::UhfIV },
  { "R31",  551250, +6500, RfSystem::K, ChannelBand::UhfIV },
  { "R32",  559250, +6500, RfSystem::K, ChannelBand::UhfIV },
  { "R33",  567250, +6500, RfSystem::K, ChannelBand::UhfIV },
  { "R34",  575250, +6500, RfSystem::K, ChannelBand::UhfIV },

  // UHF Band V: R35...R69
  { "R35",  583250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R36",  591250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R37",  599250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R38",  607250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R39",  615250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R40",  623250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R41",  631250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R42",  639250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R43",  647250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R44",  655250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R45",  663250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R46",  671250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R47",  679250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R48",  687250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R49",  695250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R50",  703250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R51",  711250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R52",  719250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R53",  727250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R54",  735250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R55",  743250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R56",  751250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R57",  759250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R58",  767250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R59",  775250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R60",  783250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R61",  791250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R62",  799250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R63",  807250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R64",  815250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R65",  823250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R66",  831250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R67",  839250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R68",  847250, +6500, RfSystem::K, ChannelBand::UhfV },
  { "R69",  855250, +6500, RfSystem::K, ChannelBand::UhfV },
};

constexpr uint16_t CHANNELS_OIRT_COUNT =
  static_cast<uint16_t>(sizeof(CHANNELS_OIRT) / sizeof(CHANNELS_OIRT[0]));

constexpr ChannelPlan CHANNEL_PLAN_OIRT = {
  CHANNEL_PLAN_OIRT_MENU_NAME,
  CHANNEL_PLAN_OIRT_TITLE,
  CHANNELS_OIRT,
  CHANNELS_OIRT_COUNT,
  CHANNEL_PLAN_OIRT_INITIAL_CHANNEL
};

// Registry of all selectable plans.  The individual descriptors stay beside
// their tables; only their addresses are collected here.
constexpr const ChannelPlan* CHANNEL_PLANS[] = {
  &CHANNEL_PLAN_BG,
  &CHANNEL_PLAN_OIRT
};



const ChannelPlan& channelPlanAt(uint8_t index)
{
  if (index >= CHANNEL_PLAN_COUNT) {
    index = 0;
  }
  return *CHANNEL_PLANS[index];
}

uint16_t findChannelIndex(const ChannelPlan& plan, const char* channelName)
{
  if ((plan.Channels == nullptr) || (channelName == nullptr)) {
    return plan.ChannelCount;
  }

  for (uint16_t i = 0; i < plan.ChannelCount; ++i) {
    const char* entryName = plan.Channels[i].Name;
    if ((entryName != nullptr) && (strcmp(entryName, channelName) == 0)) {
      return i;
    }
  }
  return plan.ChannelCount;
}

bool isValidChannelBand(ChannelBand band)
{
  switch (band) {
    case ChannelBand::VhfI:
    case ChannelBand::VhfII:
    case ChannelBand::Usb:
    case ChannelBand::VhfIII:
    case ChannelBand::Osb:
    case ChannelBand::Esb:
    case ChannelBand::UhfIV:
    case ChannelBand::UhfV:
    case ChannelBand::UhfExtended:
    case ChannelBand::User:
      return true;
  }
  return false;
}

bool validateChannelPlan(const ChannelPlan& plan)
{
  bool valid = true;
  uint16_t warningCount = 0;

  Serial.println();
  Serial.println(F("*** Channel Plan Sanity Check ***"));

  if ((plan.MenuName == nullptr) || (plan.MenuName[0] == '\0')) {
    Serial.println(F("ERROR: Channel plan has no menu name."));
    valid = false;
  }
  else {
    Serial.print(F("Menu name:     "));
    Serial.println(plan.MenuName);
    if (strlen(plan.MenuName) > (OLED_TITLE_MAX_CHARS - 2U)) {
      Serial.println(F("ERROR: Menu name is too long for the plan selector."));
      valid = false;
    }
  }

  if ((plan.Title == nullptr) || (plan.Title[0] == '\0')) {
    Serial.println(F("ERROR: Channel plan has no title."));
    valid = false;
  }
  else {
    Serial.print(F("Title:         "));
    Serial.println(plan.Title);
    if (strlen(plan.Title) > OLED_TITLE_MAX_CHARS) {
      Serial.print(F("ERROR: Plan title exceeds OLED limit of "));
      Serial.print(OLED_TITLE_MAX_CHARS);
      Serial.println(F(" characters."));
      valid = false;
    }
  }

  Serial.print(F("Entries:       "));
  Serial.println(plan.ChannelCount);

  if ((plan.Channels == nullptr) || (plan.ChannelCount == 0U)) {
    Serial.println(F("ERROR: Channel plan contains no channel entries."));
    valid = false;
  }

  if ((plan.InitialChannelName == nullptr) ||
      (plan.InitialChannelName[0] == '\0')) {
    Serial.println(F("ERROR: No initial channel name is defined."));
    valid = false;
  }
  else {
    Serial.print(F("Start channel: "));
    Serial.println(plan.InitialChannelName);
  }

  if ((plan.Channels != nullptr) && (plan.ChannelCount > 0U)) {
    uint32_t previousFrequency_kHz = 0;

    for (uint16_t i = 0; i < plan.ChannelCount; ++i) {
      const ChannelEntry& channel = plan.Channels[i];
      const bool nameValid =
        (channel.Name != nullptr) && (channel.Name[0] != '\0');

      if (!nameValid) {
        Serial.print(F("ERROR: Entry "));
        Serial.print(i + 1U);
        Serial.println(F(" has no channel name."));
        valid = false;
      }
      else {
        if (strlen(channel.Name) > OLED_CHANNEL_NAME_MAX_CHARS) {
          Serial.print(F("ERROR: Channel name '"));
          Serial.print(channel.Name);
          Serial.print(F("' exceeds OLED field width of "));
          Serial.print(OLED_CHANNEL_NAME_MAX_CHARS);
          Serial.println(F(" characters."));
          valid = false;
        }

        for (uint16_t j = 0; j < i; ++j) {
          const char* previousName = plan.Channels[j].Name;
          if ((previousName != nullptr) &&
              (strcmp(channel.Name, previousName) == 0)) {
            Serial.print(F("ERROR: Duplicate channel name '"));
            Serial.print(channel.Name);
            Serial.println(F("'."));
            valid = false;
            break;
          }
        }
      }

      if (!isValidChannelBand(channel.Band)) {
        Serial.print(F("ERROR: Invalid channel band at entry "));
        Serial.print(i + 1U);
        if (nameValid) {
          Serial.print(F(" ('"));
          Serial.print(channel.Name);
          Serial.print(F("')"));
        }
        Serial.print(F(": enum value "));
        Serial.print(static_cast<uint8_t>(channel.Band));
        Serial.println(F("."));
        valid = false;
      }
      else if (channel.Band == ChannelBand::User) {
        if ((channel.CustomBandName == nullptr) ||
            (channel.CustomBandName[0] == '\0')) {
          Serial.print(F("ERROR: User band has no label at entry "));
          Serial.println(i + 1U);
          valid = false;
        }
      }

      const RfSystemDefinition* systemDefinition =
        rfSystemDefinition(channel.System);
      if (systemDefinition == nullptr) {
        Serial.print(F("ERROR: Invalid RF system at "));
        Serial.println(nameValid ? channel.Name : "unnamed entry");
        valid = false;
      }
      else {
        if (!audioOffsetMatchesRfSystem(channel)) {
          Serial.print(F("WARNING: "));
          Serial.print(nameValid ? channel.Name : "unnamed entry");
          Serial.print(F(" system "));
          Serial.print(rfSystemName(channel.System));
          Serial.print(F(" expects audio offset "));
          printSignedFrequencyMHz(Serial, systemDefinition->ExpectedAudioOffset_kHz);
          Serial.print(F(", entry contains "));
          printSignedFrequencyMHz(Serial, channel.AudioCarrierOffset_kHz);
          Serial.println(F(". Entry remains usable."));
          ++warningCount;
        }

        TuneRequest request = {};
        if (!buildTuneRequest(channel, request)) {
          Serial.print(F("ERROR: Channel geometry cannot be derived at "));
          Serial.println(nameValid ? channel.Name : "unnamed entry");
          valid = false;
        }
      }

      bool duplicateFrequencyFound = false;
      for (uint16_t j = 0; j < i; ++j) {
        const ChannelEntry& previousChannel = plan.Channels[j];
        if (channel.VideoCarrier_kHz == previousChannel.VideoCarrier_kHz) {
          Serial.println(F("WARNING: Duplicate video carrier frequency:"));
          Serial.print(F("         "));
          Serial.print(previousChannel.Name != nullptr ? previousChannel.Name : "unnamed entry");
          Serial.print(F(" and "));
          Serial.print(nameValid ? channel.Name : "unnamed entry");
          Serial.print(F(" = "));
          printFrequencyMHz(Serial, channel.VideoCarrier_kHz);
          Serial.println(F(". Both entries remain selectable."));
          duplicateFrequencyFound = true;
          ++warningCount;
          break;
        }
      }

      if (!duplicateFrequencyFound && (i > 0U) &&
          (channel.VideoCarrier_kHz < previousFrequency_kHz)) {
        Serial.print(F("ERROR: Carrier frequencies are not ascending at entry "));
        Serial.println(i + 1U);
        valid = false;
      }
      previousFrequency_kHz = channel.VideoCarrier_kHz;
    }
  }

  if ((plan.InitialChannelName != nullptr) &&
      (plan.InitialChannelName[0] != '\0') &&
      (plan.Channels != nullptr) &&
      (plan.ChannelCount > 0U) &&
      (findChannelIndex(plan, plan.InitialChannelName) >= plan.ChannelCount)) {
    Serial.print(F("ERROR: Initial channel '"));
    Serial.print(plan.InitialChannelName);
    Serial.println(F("' was not found in the table."));
    valid = false;
  }

  Serial.print(F("Warnings:      "));
  Serial.println(warningCount);
  Serial.println(valid ? F("Result:        OK") : F("Result:        FAILED"));
  return valid;
}
