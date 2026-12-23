// PBPlayer: one player's game record (0xa0 bytes, 4 at 0x0047bdd0). g_curPlayerRec points at the
// player whose turn it is. Tables reach it through the API (GetCurPlayer +0x7c, AddStats +0x30).
#ifndef PINBALL_PBPLAYER_H
#define PINBALL_PBPLAYER_H

struct PBPlayer {
    bool IsValid();                  // 0x0042ce90 (PBSupt_ScoreValid): stats match their negations

    int ballsLeft;                   // +0x00 balls still to play (starts at the game's ball count)
    int extraBalls;                  // +0x04 pending extra balls (same player shoots again)
    int continues;                   // +0x08 continues left after the last ball (max 99)
    int extraBallsGame;              // +0x0c extra balls awarded this game (cap g_gameExtraBalls)
    int extraBallsThisBall;          // +0x10 extra balls awarded this ball (cap g_gameExtraPerBall)
    char table[0x20];                // +0x14 table this player is on ("TBL6MAIN", sub-tables)
    char name[0x20];                 // +0x34 player name
    int bonusMult;                   // +0x54 bonus multiplier, 1..0x400
    bool bonusMultHeld;              // +0x58 multiplier survives the end of ball
    bool doubleScoring;              // +0x59 PBAddScore doubles points
    char pad5a[0x60 - 0x5a];
    __int64 bonus;                   // +0x60 end-of-ball bonus (PBAddBonus)
    __int64 score;                   // +0x68
    int brassRings;                  // +0x70 PBAddStats counters (high score records, "Brass Rings",
    int ridePhotos;                  // +0x74   "Ride Photos", "Thrill Points", LIGHTS OUT column);
    int thrillPoints;                // +0x78   the bonus count pays 10,000 / 15,000 / 5,000 each
    int lightsOut;                   // +0x7c
    int loadMode;                    // +0x80 table start mode for TableDesc::Start (1 saved game, 2 new)
    char pad84[0x88 - 0x84];
    __int64 negScore;                // +0x88 -score, tamper check (PBSupt_ScoreValid)
    int negBrassRings;               // +0x90 the counters negated (tamper check)
    int negRidePhotos;               // +0x94
    int negThrillPoints;             // +0x98
    int negLightsOut;                // +0x9c
};

extern PBPlayer g_players[4];        // 0x0047bdd0
extern PBPlayer* g_curPlayerRec;     // 0x00489434

#endif
