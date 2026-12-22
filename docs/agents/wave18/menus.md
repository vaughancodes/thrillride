# Wave 18 – menus

Owned files (touch nothing else): src/pinball/pbinetscore.cpp, src/pinball/pbintcred.cpp, src/pinball/pbintentry.cpp, src/pinball/pbinthigh.cpp, src/pinball/pbintmain.cpp, src/pinball/pbintprefsadv.cpp, src/pinball/pbintvault.cpp, src/pinball/pbwon.cpp

file addr score status name (closest first); "permuter dist a -> b" = wave-18 --regs pass improved the
function (lower = closer); its best variant is build/permute/<MOD>_<addr>.best.cpp:

    src/pinball/pbwon.cpp 0x00430550 0.975 wip PBWonScores::Exchange   permuter dist 25.07 -> 13.32
    src/pinball/pbintentry.cpp 0x00409d20 0.945 wip GenericProc   permuter dist 54.79 -> 54.79
    src/pinball/pbintmain.cpp 0x0040e2b0 0.906 wip UpdateMainMarquee   permuter dist 94.68 -> 94.68
    src/pinball/pbinthigh.cpp 0x0040bb10 0.902 wip UpdateScoreMarquee   permuter dist 98.45 -> 98.45
    src/pinball/pbinetscore.cpp 0x0042a680 0.898 wip PBInet_NewAccountDialog   permuter dist 102.53 -> 95.40
    src/pinball/pbintvault.cpp 0x00412550 0.871 wip DetectBitDepth   permuter dist 129.42 -> 129.42
    src/pinball/pbinetscore.cpp 0x0042b300 0.857 wip PBPlunger_Update   permuter dist 143.77 -> 143.77
    src/pinball/pbintprefsadv.cpp 0x00411390 0.856 wip PrefsAdvScreen   permuter dist 144.27 -> 144.27
    src/pinball/pbintcred.cpp 0x00408600 0.849 equiv CreditsScroll   permuter dist 151.76 -> 150.71
    src/pinball/pbintprefsadv.cpp 0x00411b90 0.796 wip IntroAnim2   permuter dist 204.69 -> 198.04
    src/pinball/pbintentry.cpp 0x0040a630 0.757 wip GenericButtonClick   permuter dist 243.60 -> 228.89
