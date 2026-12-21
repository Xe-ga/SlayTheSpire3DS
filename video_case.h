// Regression fixture for the attack sequence at 07:20-07:26 in the supplied recording.
// Reconstruct the relevant piles, without relying on a particular shuffle.
static void video_case(Battle *b,Run *r){
    *b=(Battle){.run=r,.eN=1,.energy=3,.maxEnergy=3,.turn=4,.p={80,80},
        .e={{.alive=true,.kind=9,.f={61,111}}},
        .hand={C_PERFECTED_STRIKE,C_HEADBUTT,C_STRIKE,C_STRIKE,C_DEFEND},.handN=5,
        .disc={C_TWIN_STRIKE,C_DEFEND,C_STRIKE,C_BASH,C_SHRUG_IT_OFF},.discN=5,
        .draw={C_STRIKE,C_STRIKE},.drawN=2};
}
