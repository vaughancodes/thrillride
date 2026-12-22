# Wave 18 – draw

Owned files (touch nothing else): src/pinball/pbarle.cpp, src/pinball/pbfx.cpp, src/pinball/pbscore.cpp, src/pinball/tbbuffer.cpp, src/pinball/tbbuffer_draw.cpp

file addr score status name (closest first); "permuter dist a -> b" = wave-18 --regs pass improved the
function (lower = closer); its best variant is build/permute/<MOD>_<addr>.best.cpp:

    src/pinball/pbscore.cpp 0x0041d6c0 0.996 equiv ScoreBoardContainer::AddMessage   permuter dist 3.78 -> 3.78
    src/pinball/tbbuffer_draw.cpp 0x0041a240 0.988 equiv TBBuffer::FillRect   permuter dist 11.63 -> 11.63
    src/pinball/tbbuffer_draw.cpp 0x0041b7c0 0.988 equiv TBBlit16ZT   permuter dist 12.43 -> 12.43
    src/pinball/pbfx.cpp 0x00423d40 0.974 wip SlideEffect::Step   permuter dist 26.39 -> 26.39
    src/pinball/tbbuffer.cpp 0x0041aa90 0.974 equiv =?SetClipRect@TBBuffer@@QAEXPAVTBRect@@@Z   permuter dist 26.42 -> 26.42
    src/pinball/tbbuffer_draw.cpp 0x004191e0 0.948 wip TBBuffer::DrawBitmap   permuter dist 52.37 -> 51.41
    src/pinball/pbarle.cpp 0x004181e0 0.947 wip PBArle_Draw   permuter dist 52.99 -> 52.99
    src/pinball/pbfx.cpp 0x00422b00 0.933 wip GlowEffect::Update   permuter dist 67.71 -> 10.79
    src/pinball/pbfx.cpp 0x00424260 0.927 equiv EffectSequence::~EffectSequence   permuter dist 73.58 -> 73.58
