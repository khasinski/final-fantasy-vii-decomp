//! PSYQ=3.3 CC1=2.6.3 G=8 COMM=true

#include "main/akao_private.h"

#define AKAO_HCOUNT_PER_TICK 66 // scanlines per sequencer update
#define AKAO_MAX_TICKS 4

s16 g_AkaoVolumeTable[0x100] = {
    32640, 32384, 32128, 31872, 31616, 31360, 31104, 30848, 30592, 30336, 30080, 29824, 29568, 29312, 29056, 28800,
    28544, 28288, 28032, 27776, 27520, 27264, 27008, 26752, 26496, 26240, 25984, 25728, 25472, 25216, 24960, 24704,
    24448, 24192, 23936, 23680, 23424, 23168, 22912, 22656, 22400, 22144, 21888, 21632, 21376, 21120, 20864, 20608,
    20352, 20096, 19840, 19584, 19328, 19072, 18816, 18560, 18304, 18048, 17792, 17536, 17280, 17024, 16768, 16512,
    16256, 16000, 15744, 15488, 15232, 14976, 14720, 14464, 14208, 13952, 13696, 13440, 13184, 12928, 12672, 12416,
    12160, 11904, 11648, 11392, 11136, 10880, 10624, 10368, 10112, 9856, 9600, 9344, 9088, 8832, 8576, 8320, 8064,
    7808, 7552, 7296, 7040, 6784, 6528, 6272, 6016, 5760, 5504, 5248, 4992, 4736, 4480, 4224, 3968, 3712, 3456, 3200,
    2944, 2688, 2432, 2176, 1920, 1664, 1408, 1152, 896, 640, 384, 128, -128, -384, -640, -896, -1152, -1408, -1664,
    -1920, -2176, -2432, -2688, -2944, -3200, -3456, -3712, -3968, -4224, -4480, -4736, -4992, -5248, -5504, -5760,
    -6016, -6272, -6528, -6784, -7040, -7296, -7552, -7808, -8064, -8320, -8576, -8832, -9088, -9344, -9600, -9856,
    -10112, -10368, -10624, -10880, -11136, -11392, -11648, -11904, -12160, -12416, -12672, -12928, -13184, -13440,
    -13696, -13952, -14208, -14464, -14720, -14976, -15232, -15488, -15744, -16000, -16256, -16512, -16768, -17024,
    -17280, -17536, -17792, -18048, -18304, -18560, -18816, -19072, -19328, -19584, -19840, -20096, -20352, -20608,
    -20864, -21120, -21376, -21632, -21888, -22144, -22400, -22656, -22912, -23168, -23424, -23680, -23936, -24192,
    -24448, -24704, -24960, -25216, -25472, -25728, -25984, -26240, -26496, -26752, -27008, -27264, -27520, -27776,
    -28032, -28288, -28544, -28800, -29056, -29312, -29568, -29824, -30080, -30336, -30592, -30848, -31104, -31360,
    -31616, -31872, -32128, -32384, -32640,
};
s16 s_LfoWaveSquareFadeIn[12] = {8191, -8191, 16383, -16383, 24575, -24575, 32767, -32767, 0, 0, -2, 0};
s16 s_LfoWaveSquare[6] = {32767, -32767, 0, 0, -2, 0};
s16 s_LfoWaveSquareUpFadeIn[10] = {8191, 0, 16383, 0, 24575, 0, 32767, 0, 0, -2};
s16 s_LfoWaveSquareUp[6] = {32767, 0, 32767, 0, 0, -2};
s16 s_LfoWaveSquareDownFadeIn[10] = {-8191, 0, -16383, 0, -24575, 0, -32767, 0, 0, -2};
s16 s_LfoWaveSquareDown[6] = {-32767, 0, -32767, 0, 0, -2};
s16 s_LfoWaveSineFadeIn[160] = {
    0, 1280, 2530, 4813, 5790, 6625, 7297, 7789, 8090, 8191, 8092, 7793, 7302, 6632, 5799, 4823, 3728, 2542, 1293, 0,
    -1268, -2518, -3706, -4803, -5782, -6618, -7292, -7786, -8089, -8192, -8095, -7798, -7309, -6641, -5809, -4835,
    -3741, -2556, -1307, 0, 2561, 5060, 9626, 11580, 13250, 14594, 15578, 16180, 16383, 16184, 15586, 14605, 13265,
    11599, 9647, 7457, 5085, 2587, 0, -2536, -5036, -7412, -9605, -11563, -13235, -14583, -15571, -16177, -16384,
    -16189, -15595, -14618, -13281, -11618, -9669, -7482, -5111, -2614, 0, 3842, 7590, 14439, 17370, 19875, 21891,
    23367, 24270, 24575, 24276, 23379, 21908, 19898, 17398, 14470, 11186, 7627, 3881, 0, -3804, -7554, -11118,
    -14408, -17344, -19853, -21874, -23357, -24265, -24576, -24284, -23393, -21927, -19922, -17427, -14503, -11223,
    -7666, -3921, 0, 5123, 10120, 19252, 23161, 26500, 29188, 31157, 32360, 32767, 32369, 31173, 29211, 26531, 23198,
    19294, 14915, 10170, 5175, 0, -5072, -10072, -14823, -19210, -23125, -26470, -29165, -31142, -32353, -32768,
    -32378, -31190, -29236, -26562, -23235, -19337, -14963, -10221, -5227, 0, 0, -39, 0,
};
s16 s_LfoWaveSine[42] = {
    0, 5123, 10120, 19252, 23161, 26500, 29188, 31157, 32360, 32767, 32369, 31173, 29211, 26531, 23198, 19294, 14915,
    10170, 5175, 0, -5072, -10072, -14823, -19210, -23125, -26470, -29165, -31142, -32353, -32768, -32378, -31190,
    -29236, -26562, -23235, -19337, -14963, -10221, -5227, 0, 0, -39,
};
s16 s_LfoWaveFastSineFadeIn[84] = {
    0, 2530, 4813, 6625, 7789, 8191, 7793, 6632, 4823, 2542, 13, -2518, -4803, -6618, -7786, -8192, -7798, -6641,
    -4835, -2556, 0, 5060, 9626, 13250, 15578, 16383, 15586, 13265, 9647, 5085, 26, -5036, -9605, -13235, -15571,
    -16384, -15595, -13281, -9669, -5111, 0, 7590, 14439, 19875, 23367, 24575, 23379, 19898, 14470, 7627, 39, -7554,
    -14408, -19853, -23357, -24576, -23393, -19922, -14503, -7666, 0, 10120, 19252, 26500, 31157, 32767, 31173,
    26531, 19294, 10170, 52, -10072, -19210, -26470, -31142, -32768, -31190, -26562, -19337, -10221, 0, 0, -20, 0,
};
s16 s_LfoWaveFastSine[24] = {
    0, 10120, 19252, 26500, 31157, 32767, 31173, 26531, 19294, 10170, 52, -10072, -19210, -26470, -31142, -32768,
    -31190, -26562, -19337, -10221, 0, 0, -20, 0,
};
s16 s_LfoWaveTriangleFadeIn[68] = {
    0, 2047, 4095, 6143, 8191, 6143, 4095, 2047, 0, -2047, -4095, -6143, -8191, -6143, -4095, -2047, 0, 4095, 8191,
    12287, 16383, 12287, 8191, 4095, 0, -4095, -8191, -12287, -16383, -12287, -8191, -4095, 0, 6143, 12287, 18431,
    24575, 18431, 12287, 6143, 0, -6143, -12287, -18431, -24575, -18431, -12287, -6143, 0, 8191, 16383, 24575, 32767,
    24575, 16383, 8191, 0, -8191, -16383, -24575, -32767, -24575, -16383, -8191, 0, 0, -16, 0,
};
s16 s_LfoWaveTriangle[20] = {
    0, 8191, 16383, 24575, 32767, 24575, 16383, 8191, 0, -8191, -16383, -24575, -32767, -24575, -16383, -8191, 0, 0,
    -16, 0,
};
s16 s_LfoWaveRandom[260] = {
    0, 12797, 32005, -2563, -4882, 31036, 30160, 2044, -3055, -15627, 26127, 13070, 16362, -16671, -29678, 6177,
    -20485, 18944, -11289, -2827, -7881, -6189, 21005, 4355, -20769, 19192, 1862, 28916, -28991, -26855, 13586,
    -2560, 6912, -19223, 15134, -20971, -25400, 26105, -15581, 29176, 11505, -23036, -27908, -14066, -20471, 4325,
    2052, -32767, 4858, 4376, -6391, 18424, -27175, -8932, 6921, 3060, 31740, 8447, -27644, 32252, -29963, -18665,
    29945, 11004, -8954, -10253, -2819, 1544, -3560, 27103, -17401, 19191, -30229, -17625, 4361, 32751, 13845, -4915,
    30241, -26603, 22223, -11258, 13090, -8218, -20726, -17931, -12792, 23813, -16402, -4070, 8424, -24810, -29454,
    -15641, -11730, -14847, -17968, -32500, 17187, 10461, -26889, 23612, -24610, -20760, -18917, 16115, 5128, -9495,
    11275, -20173, -22303, 1498, 2324, 20002, -24, -30735, 8688, -29403, 32252, 7408, 24081, 15848, -14582, -28905,
    -16, 27149, -29, 4851, 1055, 30732, -15121, 23298, 15618, 754, 5401, -9515, -17143, -28135, -2813, 25309, 14342,
    3878, -22277, -7938, -2333, 3586, 528, 17414, -27436, -12022, -22458, 4337, 6860, -16899, 6704, -24341, 24554,
    -16624, -17425, -8421, -15860, 10976, 16114, -20953, 20481, -1571, 13841, -21222, 2015, 27909, 6669, -18725,
    27947, 13831, -1076, 16904, 3873, 14070, -14330, 1539, -553, 30743, 1541, -20725, -27140, 4332, -22770, -21005,
    26127, -16910, -8456, -7135, -19993, -787, 23324, -24311, -13070, -2573, -25861, -19433, -27928, 32520, 19450,
    -30211, 15388, -785, -3365, 18973, 26397, -10497, 26074, -3588, 28170, 2572, 4600, 18946, 23548, -5370, -23059,
    12518, -32751, -11724, 2296, 17372, -2551, -22798, -26099, 28678, -2582, -25348, -32482, -21018, -6642, -27145,
    -19708, -25345, -4118, -2791, -1536, 15094, -14379, 10018, -17608, 17361, 30701, 18696, -12798, -21745, 15851,
    -9462, 25601, 16377, 30450, -27895, -11761, 29925, 0, 0, -256, 0,
};
s16* g_AkaoWaveTableKey[0x10] = {
    s_LfoWaveSquareFadeIn, s_LfoWaveSquare, s_LfoWaveSquareUpFadeIn, s_LfoWaveSquareUp, s_LfoWaveSquareDownFadeIn,
    s_LfoWaveSquareDown, s_LfoWaveSineFadeIn, s_LfoWaveSine, s_LfoWaveTriangleFadeIn, s_LfoWaveTriangle,
    s_LfoWaveFastSineFadeIn, s_LfoWaveFastSine, s_LfoWaveRandom, s_LfoWaveTriangle, s_LfoWaveTriangleFadeIn,
    s_LfoWaveTriangle,
};

inline void AkaoOp_A0_FinishChannel(AkaoChannel* track);
void AkaoOp_A1_LoadInstrument(AkaoChannel* track);
void AkaoOp_A2_NextNoteLength(AkaoChannel* track);
void AkaoOp_A3_MasterVol(AkaoChannel* track);
void AkaoOp_A4_PitchBendSlide(AkaoChannel* track);
void AkaoOp_A5_SetOctave(AkaoChannel* track);
void AkaoOp_A6_IncOctave(AkaoChannel* track);
void AkaoOp_A7_DecOctave(AkaoChannel* track);
void AkaoOp_A8_SetVol(AkaoChannel* track);
void AkaoOp_A9_SetVolSlide(AkaoChannel* track);
void AkaoOp_AA_SetPan(AkaoChannel* track);
void AkaoOp_AB_SetPanSlide(AkaoChannel* track);
void AkaoOp_AC_NoiseClockFreq(AkaoChannel* track);
void AkaoOp_AD_SetAr(AkaoChannel* track);
void AkaoOp_AE_SetDr(AkaoChannel* track);
void AkaoOp_AF_SetSl(AkaoChannel* track);
void AkaoOp_B0_SetVoiceDrSl(AkaoChannel* track);
void AkaoOp_B1_SetSr(AkaoChannel* track);
void AkaoOp_B2_SetRr(AkaoChannel* track);
void AkaoOp_B3_ResetAdsr(AkaoChannel* track);
void AkaoOp_B4_Vibrato(AkaoChannel* track);
void AkaoOp_B5_VibratoDepth(AkaoChannel* track);
void AkaoOp_B6_VibratoOff(AkaoChannel* track);
void AkaoOp_B7_AttackMode(AkaoChannel* track);
void AkaoOp_B8_Tremolo(AkaoChannel* track);
void AkaoOp_B9_TremoloDepth(AkaoChannel* track);
void AkaoOp_BA_TremoloOff(AkaoChannel* track);
void AkaoOp_BB_SustainMode(AkaoChannel* track);
void AkaoOp_BC_SetPanLfo(AkaoChannel* track);
void AkaoOp_BD_PanLfoDepth(AkaoChannel* track);
void AkaoOp_BE_PanLfoOff(AkaoChannel* track);
void AkaoOp_BF_ReleaseMode(AkaoChannel* track);
void AkaoOp_C0_TransposeAbsolute(AkaoChannel* track);
void AkaoOp_C1_TransposeRelative(AkaoChannel* track);
void AkaoOp_C2_ReverbOn(AkaoChannel* track);
inline void AkaoOp_C3_ReverbOff(AkaoChannel* track);
inline void AkaoOp_C4_NoiseOn(AkaoChannel* track);
inline void AkaoOp_C5_NoiseOff(AkaoChannel* track);
inline void AkaoOp_C6_PitchLfoOn(AkaoChannel* track);
inline void AkaoOp_C7_PitchLfoOff(AkaoChannel* track);
void AkaoOp_C8_LoopPoint(AkaoChannel* track);
void AkaoOp_C9_LoopReturnTimes(AkaoChannel* track);
void AkaoOp_CA_LoopReturn(AkaoChannel* track);
void AkaoOp_CB_SfxReset(AkaoChannel* track);
void AkaoOp_CC_LegatoOn(AkaoChannel* track);
void AkaoOp_CD_LegatoOff(AkaoChannel* track);
void AkaoOp_CE_NoiseSwitch(AkaoChannel* track);
void AkaoOp_CF_NoiseToggleDelayed(AkaoChannel* track);
void AkaoOp_D0_FullLengthOn(AkaoChannel* track);
void AkaoOp_D1_FullLengthOff(AkaoChannel* track);
void AkaoOp_D2_FrequencyModulationSwitch(AkaoChannel* track);
void AkaoOp_D3_FrequencyModulationToggleDelayed(AkaoChannel* track);
void AkaoOp_D4_SideChainPitchOn(AkaoChannel* track);
void AkaoOp_D5_SideChainPitchOff(AkaoChannel* track);
void AkaoOp_D6_SideChainVolOn(AkaoChannel* track);
void AkaoOp_D7_SideChainVolOff(AkaoChannel* track);
void AkaoOp_D8_FineTuningAbsolute(AkaoChannel* track);
void AkaoOp_D9_FineTuningRelative(AkaoChannel* track);
void AkaoOp_DA_NextNoteLengthRelative(AkaoChannel* track);
void AkaoOp_Null(AkaoChannel* track);
void AkaoOp_E8_Tempo(AkaoChannel* track);
void AkaoOp_E9_TempoSlide(AkaoChannel* track);
void AkaoOp_EA_ReverbDepth(AkaoChannel* track);
void AkaoOp_EB_ReverbDepthSlide(AkaoChannel* track);
void AkaoOp_EC_ReverbPan(AkaoChannel* track);
void AkaoOp_ED_ReverbPanSlide(AkaoChannel* track);
void AkaoOp_EE_Jump(AkaoChannel* track);
void AkaoOp_EF_JumpConditional(AkaoChannel* track);
void AkaoOp_F0_JumpOrFinish(AkaoChannel* track);
void AkaoOp_F1_LoopJumpTimes(AkaoChannel* track);
void AkaoOp_F2_DrumModeOn(AkaoChannel* track);
void AkaoOp_F3_DrumModeOff(AkaoChannel* track);
void AkaoOp_F4_MuteMusic(AkaoChannel* track);
void AkaoOp_FD_TimeSignature(AkaoChannel* track);
void AkaoOp_FE_MeasureNumber(AkaoChannel* track);

void (*g_AkaoOpcodeHandler[96])() = {
    AkaoOp_A0_FinishChannel, AkaoOp_A1_LoadInstrument, AkaoOp_A2_NextNoteLength, AkaoOp_A3_MasterVol,
    AkaoOp_A4_PitchBendSlide, AkaoOp_A5_SetOctave, AkaoOp_A6_IncOctave, AkaoOp_A7_DecOctave, AkaoOp_A8_SetVol,
    AkaoOp_A9_SetVolSlide, AkaoOp_AA_SetPan, AkaoOp_AB_SetPanSlide, AkaoOp_AC_NoiseClockFreq, AkaoOp_AD_SetAr,
    AkaoOp_AE_SetDr, AkaoOp_AF_SetSl, AkaoOp_B0_SetVoiceDrSl, AkaoOp_B1_SetSr, AkaoOp_B2_SetRr, AkaoOp_B3_ResetAdsr,
    AkaoOp_B4_Vibrato, AkaoOp_B5_VibratoDepth, AkaoOp_B6_VibratoOff, AkaoOp_B7_AttackMode, AkaoOp_B8_Tremolo,
    AkaoOp_B9_TremoloDepth, AkaoOp_BA_TremoloOff, AkaoOp_BB_SustainMode, AkaoOp_BC_SetPanLfo, AkaoOp_BD_PanLfoDepth,
    AkaoOp_BE_PanLfoOff, AkaoOp_BF_ReleaseMode, AkaoOp_C0_TransposeAbsolute, AkaoOp_C1_TransposeRelative,
    AkaoOp_C2_ReverbOn, AkaoOp_C3_ReverbOff, AkaoOp_C4_NoiseOn, AkaoOp_C5_NoiseOff, AkaoOp_C6_PitchLfoOn,
    AkaoOp_C7_PitchLfoOff, AkaoOp_C8_LoopPoint, AkaoOp_C9_LoopReturnTimes, AkaoOp_CA_LoopReturn, AkaoOp_CB_SfxReset,
    AkaoOp_CC_LegatoOn, AkaoOp_CD_LegatoOff, AkaoOp_CE_NoiseSwitch, AkaoOp_CF_NoiseToggleDelayed,
    AkaoOp_D0_FullLengthOn, AkaoOp_D1_FullLengthOff, AkaoOp_D2_FrequencyModulationSwitch,
    AkaoOp_D3_FrequencyModulationToggleDelayed,
    AkaoOp_D4_SideChainPitchOn, AkaoOp_D5_SideChainPitchOff, AkaoOp_D6_SideChainVolOn,
    AkaoOp_D7_SideChainVolOff, AkaoOp_D8_FineTuningAbsolute, AkaoOp_D9_FineTuningRelative,
    AkaoOp_DA_NextNoteLengthRelative, AkaoOp_Null, AkaoOp_Null, AkaoOp_Null, AkaoOp_Null, AkaoOp_Null, AkaoOp_Null,
    AkaoOp_Null, AkaoOp_Null, AkaoOp_Null, AkaoOp_Null, AkaoOp_Null, AkaoOp_Null, AkaoOp_Null, AkaoOp_E8_Tempo,
    AkaoOp_E9_TempoSlide, AkaoOp_EA_ReverbDepth, AkaoOp_EB_ReverbDepthSlide, AkaoOp_EC_ReverbPan,
    AkaoOp_ED_ReverbPanSlide, AkaoOp_EE_Jump, AkaoOp_EF_JumpConditional, AkaoOp_F0_JumpOrFinish,
    AkaoOp_F1_LoopJumpTimes, AkaoOp_F2_DrumModeOn, AkaoOp_F3_DrumModeOff, AkaoOp_F4_MuteMusic, AkaoOp_Null,
    AkaoOp_Null, AkaoOp_Null, AkaoOp_Null, AkaoOp_Null, AkaoOp_Null, AkaoOp_Null, AkaoOp_Null,
    AkaoOp_FD_TimeSignature, AkaoOp_FE_MeasureNumber, AkaoOp_Null,
};
u16 g_AkaoSlideTick = 0; // the CD and music volumes slide on every fourth tick
u16 g_AkaoPrevTick = 0;  // unused
u16 g_AkaoLastHcount = 0;
u16 g_AkaoHcountRest = 0;             // unused
u8 g_AkaoSlideWork[4] = {0, 0, 0, 0}; // unused

inline void AkaoUpdateCdVolume(void) {
    g_SpuCommonAttr->mask = SPU_COMMON_CDVOLL | SPU_COMMON_CDVOLR | SPU_COMMON_CDREV;
    g_SpuCommonAttr->cd.volume.left = g_SpuCommonAttr->cd.volume.right = FIXED_HI(g_AkaoConfig->cdVol);
    g_SpuCommonAttr->cd.reverb = SPU_OFF;
    SpuSetCommonAttr(g_SpuCommonAttr);
}

void AkaoUpdateMusicSlides(void) {
    if (g_AkaoConfig->tempoSlideSteps) {
        g_AkaoConfig->tempoSlideSteps--;
        g_AkaoConfig->tempo += g_AkaoConfig->tempoSlideStep;
    }
    if (g_AkaoConfig->reverbDepthSlideSteps) {
        g_AkaoConfig->reverbDepthSlideSteps--;
        g_AkaoConfig->reverbDepth += g_AkaoConfig->reverbDepthSlideStep;
        g_AkaoConfig->updateFlags |= AKAO_UPDATE_REVERB;
    }
    if (g_AkaoConfig->reverbPanSlideSteps) {
        g_AkaoConfig->reverbPanSlideSteps--;
        g_AkaoConfig->reverbPan = (g_AkaoConfig->reverbPan + g_AkaoConfig->reverbPanSlideStep) & 0x7FFF;
        g_AkaoConfig->updateFlags |= AKAO_UPDATE_REVERB;
    }
}

void AkaoUpdateSlideAndDelay(AkaoChannel* channel) {
    s32 value;

    if (channel->volSlideSteps) {
        channel->volSlideSteps--;
        value = channel->volumeLevel + channel->volSlideStep;
        if ((value & 0xFFC00000) != (channel->volumeLevel & 0xFFC00000)) {
            channel->voiceAttr.mask |= AKAO_UPDATE_SPU_VOICE;
        }
        channel->volumeLevel = value;
    }
    if (channel->volPanSlideSteps) {
        channel->volPanSlideSteps--;
        value = channel->volPan + channel->volPanSlideStep;
        if ((value & 0xFF00) != (channel->volPan & 0xFF00)) {
            channel->voiceAttr.mask |= AKAO_UPDATE_SPU_VOICE;
        }
        channel->volPan = value;
    }
    if (channel->noiseSwitchDelay && --channel->noiseSwitchDelay == 0) {
        if (channel->playingType == AKAO_MUSIC) {
            g_AkaoConfig->noiseMask ^= g_AkaoChannelMask;
        } else {
            g_AkaoConfig->sfxNoiseMask ^= g_AkaoChannelMask;
        }
        g_AkaoConfig->updateFlags |= AKAO_UPDATE_NOISE_CLOCK;
        AkaoUpdateNoiseVoices();
    }
    if (channel->pitchLfoSwitchDelay && --channel->pitchLfoSwitchDelay == 0) {
        if (channel->playingType == AKAO_MUSIC) {
            g_AkaoConfig->pitchLfoMask ^= g_AkaoChannelMask;
        } else {
            g_AkaoConfig->sfxPitchLfoMask ^= g_AkaoChannelMask;
        }
        AkaoUpdatePitchLfoVoices();
    }
    if (channel->vibratoDelayCur) {
        channel->vibratoDelayCur--;
    }
    if (channel->tremoloDelayCur) {
        channel->tremoloDelayCur--;
    }
    if (channel->pitchSlideStepsCur) {
        channel->pitchSlideStepsCur--;
        value = channel->pitchSlide + channel->pitchSlideStep;
        if ((value & 0xFFFF0000) != (channel->pitchSlide & 0xFFFF0000)) {
            channel->voiceAttr.mask |= SPU_VOICE_PITCH;
        }
        channel->pitchSlide = value;
    }
}

// Next value of an LFO wave. Two zeros in a row end the wave: the value after them is the distance back to its loop.
inline s16 AkaoNextPanLfoSample(AkaoChannel* channel) {
    s16* wave;
    s16 sample;

    while (1) {
        wave = channel->panLfoWave;
        sample = wave[0];
        if (sample) {
            channel->panLfoWave = wave + 1;
            return sample;
        }
        if (wave[1]) {
            break;
        }
        channel->panLfoWave += wave[2];
    }
    channel->panLfoWave = wave + 1;
    return 0;
}

inline s16 AkaoNextTremoloSample(AkaoChannel* channel) {
    s16* wave;
    s16 sample;

    while (1) {
        wave = channel->tremoloWave;
        sample = wave[0];
        if (sample) {
            channel->tremoloWave = wave + 1;
            return sample;
        }
        if (wave[1]) {
            break;
        }
        channel->tremoloWave += wave[2];
    }
    channel->tremoloWave = wave + 1;
    return 0;
}

inline s16 AkaoNextVibratoSample(AkaoChannel* channel) {
    s16* wave;
    s16 sample;

    while (1) {
        wave = channel->vibratoWave;
        sample = wave[0];
        if (sample) {
            channel->vibratoWave = wave + 1;
            return sample;
        }
        if (wave[1]) {
            break;
        }
        channel->vibratoWave += wave[2];
    }
    channel->vibratoWave = wave + 1;
    return 0;
}

void AkaoUpdatePitchAndVol(void) {
    AkaoChannel* channel;
    u32 active;
    u32 mask;
    s32 value;
    s32 volume;
    u16 musicVolume;

    if ((g_AkaoSlideTick = (g_AkaoSlideTick + 1) & 3) == 0) {
        if (g_AkaoConfig->cdVolSlideSteps) {
            volume = g_AkaoConfig->cdVol;
            g_AkaoConfig->cdVolSlideSteps--;
            value = volume + g_AkaoConfig->cdVolSlideStep;
            g_AkaoConfig->cdVol = value;
            if ((value & 0xFFFF0000) != (volume & 0xFFFF0000)) {
                AkaoUpdateCdVolume();
            }
        }
        if (g_AkaoConfig->volMulMusicSlideSteps) {
            g_AkaoConfig->volMulMusicSlideSteps--;
            value = g_AkaoConfig->volMulMusic + g_AkaoConfig->volMulMusicSlideStep;
            if ((value & (AKAO_VOL_MAX << 16)) != (g_AkaoConfig->volMulMusic & (AKAO_VOL_MAX << 16))) {
                AkaoMusicVolReset();
            }
            g_AkaoConfig->volMulMusic = value;
        }
    }

    musicVolume = (g_AkaoConfig->volMulMusic >> 16) & AKAO_VOL_MAX;
    active = ((g_AkaoConfig->sfxActiveMask & AKAO_VOICES_SFX) ^ AKAO_VOICES_ALL) & g_AkaoConfig->activeMask;
    if (active) {
        channel = g_Channels;
        mask = 1;
        do {
            if (channel->keyed && (active & mask)) {
                if ((channel->updateFlags & AKAO_UPDATE_VIBRATO) && !channel->vibratoDelayCur &&
                    !--channel->vibratoRateCur) {
                    channel->vibratoRateCur = channel->vibratoRate;
                    value = (channel->vibratoBase * AkaoNextVibratoSample(channel)) >> 16;
                    if (value != channel->vibratoPitch) {
                        channel->vibratoPitch = value;
                        channel->voiceAttr.mask |= SPU_VOICE_PITCH;
                        if (value >= 0) {
                            channel->vibratoPitch = value * 2;
                        }
                    }
                }
                if ((channel->updateFlags & AKAO_UPDATE_TREMOLO) && !channel->tremoloDelayCur &&
                    !--channel->tremoloRateCur) {
                    channel->tremoloRateCur = channel->tremoloRate;
                    value = (((s16)FIXED_HI(channel->volumeLevel) * channel->tremoloDepth) << 9) >> 16;
                    value = (value * AkaoNextTremoloSample(channel)) >> 15;
                    if (value != channel->tremoloVol) {
                        channel->tremoloVol = value;
                        channel->voiceAttr.mask |= AKAO_UPDATE_SPU_VOICE;
                    }
                }
                if ((channel->updateFlags & AKAO_UPDATE_PAN_LFO) && !--channel->panLfoRateCur) {
                    channel->panLfoRateCur = channel->panLfoRate;
                    value = (channel->panLfoDepth * AkaoNextPanLfoSample(channel)) >> 15;
                    if (value != channel->panLfoVol) {
                        channel->panLfoVol = value;
                        channel->voiceAttr.mask |= AKAO_UPDATE_SPU_VOICE;
                    }
                }
                if (channel->updateFlags & AKAO_UPDATE_MUTE) {
                    channel->voiceAttr.volume.left = 0;
                    channel->voiceAttr.volume.right = 0;
                    channel->voiceAttr.mask |= AKAO_UPDATE_SPU_VOICE;
                } else if (channel->voiceAttr.mask & AKAO_UPDATE_SPU_VOICE) {
                    volume =
                        (((s16)FIXED_HI(channel->volumeLevel) * channel->volumeMultiplier) >> 7) + channel->tremoloVol;
                    volume = (musicVolume * volume) >> 7;
                    value = ((channel->volPan >> 8) + channel->panLfoVol) & 0xFF;
                    switch (g_AkaoConfig->stereoMono) {
                    case AKAO_STEREO_CHANNELS:
                        channel->voiceAttr.volume.left = (volume * g_AkaoVolumeTable[value]) >> 15;
                        channel->voiceAttr.volume.right = (volume * g_AkaoVolumeTable[value ^ AKAO_PAN_RIGHT]) >> 15;
                        if (mask & AKAO_VOICES_ODD) {
                            channel->voiceAttr.volume.right = ~channel->voiceAttr.volume.right;
                        } else {
                            channel->voiceAttr.volume.left = ~channel->voiceAttr.volume.left;
                        }
                        break;
                    case AKAO_STEREO:
                        channel->voiceAttr.volume.left = (volume * g_AkaoVolumeTable[value]) >> 15;
                        channel->voiceAttr.volume.right = (volume * g_AkaoVolumeTable[value ^ AKAO_PAN_RIGHT]) >> 15;
                        break;
                    default:
                        channel->voiceAttr.volume.left = channel->voiceAttr.volume.right =
                            (volume * g_AkaoVolumeTable[AKAO_PAN_CENTER]) >> 15;
                        break;
                    }
                }
                if (channel->updateFlags & AKAO_UPDATE_SIDE_CHAIN_PITCH) {
                    channel->voiceAttr.pitch =
                        (channel[-1].voiceAttr.pitch + channel->vibratoPitch + FIXED_HI(channel->pitchSlide)) & 0x3FFF;
                    channel->voiceAttr.mask |= SPU_VOICE_PITCH;
                } else if (channel->voiceAttr.mask & SPU_VOICE_PITCH) {
                    channel->voiceAttr.pitch =
                        (channel->basePitch + channel->vibratoPitch + FIXED_HI(channel->pitchSlide)) & 0x3FFF;
                }
            }
            if (active & mask) {
                active ^= mask;
            }
            mask <<= 1;
            channel++;
        } while (active);
    }

    active = g_AkaoConfig->sfxActiveMask;
    if (active) {
        channel = &g_Channels[AKAO_FIRST_SFX_CHANNEL];
        mask = 1 << AKAO_FIRST_SFX_VOICE;
        do {
            if (channel->keyed && (active & mask)) {
                if ((channel->updateFlags & AKAO_UPDATE_VIBRATO) && !channel->vibratoDelayCur &&
                    !--channel->vibratoRateCur) {
                    channel->vibratoRateCur = channel->vibratoRate;
                    value = (channel->vibratoBase * AkaoNextVibratoSample(channel)) >> 16;
                    if (value != channel->vibratoPitch) {
                        channel->vibratoPitch = value;
                        channel->voiceAttr.mask |= SPU_VOICE_PITCH;
                        if (value >= 0) {
                            channel->vibratoPitch = value * 2;
                        }
                    }
                }
                if ((channel->updateFlags & AKAO_UPDATE_TREMOLO) && !channel->tremoloDelayCur &&
                    !--channel->tremoloRateCur) {
                    channel->tremoloRateCur = channel->tremoloRate;
                    value = (((s16)FIXED_HI(channel->volumeLevel) * channel->tremoloDepth) << 9) >> 16;
                    value = (value * AkaoNextTremoloSample(channel)) >> 15;
                    if (value != channel->tremoloVol) {
                        channel->tremoloVol = value;
                        channel->voiceAttr.mask |= AKAO_UPDATE_SPU_VOICE;
                    }
                }
                if ((channel->updateFlags & AKAO_UPDATE_PAN_LFO) && !--channel->panLfoRateCur) {
                    channel->panLfoRateCur = channel->panLfoRate;
                    value = (channel->panLfoDepth * AkaoNextPanLfoSample(channel)) >> 16;
                    if (value != channel->panLfoVol) {
                        channel->panLfoVol = value;
                        channel->voiceAttr.mask |= AKAO_UPDATE_SPU_VOICE;
                    }
                }
                if ((channel->voiceAttr.mask & AKAO_UPDATE_SPU_VOICE) ||
                    (channel->updateFlags & AKAO_UPDATE_SIDE_CHAIN_VOL)) {
                    if (channel->updateFlags & AKAO_UPDATE_SIDE_CHAIN_VOL) {
                        channel->voiceAttr.mask |= AKAO_UPDATE_SPU_VOICE;
                        volume = (((s16)(channel[-1].voiceAttr.pitch * 2) * channel->volumeMultiplier) >> 7) +
                                 channel->tremoloVol;
                    } else {
                        volume = (((s16)FIXED_HI(channel->volumeLevel) * channel->volumeMultiplier) >> 7) +
                                 channel->tremoloVol;
                    }
                    value = ((channel->volPan >> 8) + channel->panLfoVol) & 0xFF;
                    switch (g_AkaoConfig->stereoMono) {
                    case AKAO_STEREO_CHANNELS:
                        channel->voiceAttr.volume.left = (volume * g_AkaoVolumeTable[value]) >> 15;
                        channel->voiceAttr.volume.right = (volume * g_AkaoVolumeTable[value ^ AKAO_PAN_RIGHT]) >> 15;
                        if (mask & AKAO_VOICES_ODD) {
                            channel->voiceAttr.volume.right = ~channel->voiceAttr.volume.right;
                        } else {
                            channel->voiceAttr.volume.left = ~channel->voiceAttr.volume.left;
                        }
                        break;
                    case AKAO_STEREO:
                        channel->voiceAttr.volume.left = (volume * g_AkaoVolumeTable[value]) >> 15;
                        channel->voiceAttr.volume.right = (volume * g_AkaoVolumeTable[value ^ AKAO_PAN_RIGHT]) >> 15;
                        break;
                    default:
                        channel->voiceAttr.volume.left = channel->voiceAttr.volume.right =
                            (volume * g_AkaoVolumeTable[AKAO_PAN_CENTER]) >> 15;
                        break;
                    }
                }
                if (channel->updateFlags & AKAO_UPDATE_SIDE_CHAIN_PITCH) {
                    channel->voiceAttr.pitch =
                        (channel[-1].voiceAttr.pitch + channel->vibratoPitch + FIXED_HI(channel->pitchSlide)) & 0x3FFF;
                    channel->voiceAttr.mask |= SPU_VOICE_PITCH;
                } else if (channel->voiceAttr.mask & SPU_VOICE_PITCH) {
                    channel->voiceAttr.pitch =
                        (channel->basePitch + channel->vibratoPitch + FIXED_HI(channel->pitchSlide)) & 0x3FFF;
                }
            }
            if (active & mask) {
                active ^= mask;
            }
            mask <<= 1;
            channel++;
        } while (active);
    }
}

void AkaoUpdateKeysOn(void) {
    AkaoChannel* channel;
    u32 active;
    u32 mask;
    u32 voices;

    voices = 0;
    if (g_AkaoConfig->updateFlags & AKAO_UPDATE_REVERB) {
        g_ReverbAttr->mask = SPU_REV_DEPTHL | SPU_REV_DEPTHR;
        g_ReverbAttr->depth.right = g_ReverbAttr->depth.left = FIXED_HI(g_AkaoConfig->reverbDepth);
        SpuSetReverbDepth(g_ReverbAttr);
        g_AkaoConfig->updateFlags ^= AKAO_UPDATE_REVERB;
    }
    if (g_AkaoConfig->updateFlags & AKAO_UPDATE_NOISE_CLOCK) {
        SpuSetNoiseClock(g_AkaoConfig->sfxActiveMask ? g_AkaoConfig->sfxNoiseClock : g_AkaoConfig->noiseClock);
        g_AkaoConfig->updateFlags ^= AKAO_UPDATE_NOISE_CLOCK;
    }
    active = ((g_AkaoConfig->sfxActiveMask & AKAO_VOICES_SFX) ^ AKAO_VOICES_ALL) & g_AkaoConfig->activeMask;
    if (active) {
        channel = g_Channels;
        mask = 1;
        do {
            if (active & mask) {
                if (channel->keyOn) {
                    voices |= mask;
                    channel->keyOn = 0;
                }
                if (channel->voiceAttr.mask) {
                    SpuSetVoiceAttr(&channel->voiceAttr);
                    channel->voiceAttr.mask = 0;
                }
                active ^= mask;
            }
            mask <<= 1;
            channel++;
        } while (active);
    }
    active = g_AkaoConfig->sfxActiveMask;
    if (active) {
        channel = &g_Channels[AKAO_FIRST_SFX_CHANNEL];
        mask = 1 << AKAO_FIRST_SFX_VOICE;
        do {
            if (active & mask) {
                if (channel->keyOn) {
                    voices |= mask;
                    channel->keyOn = 0;
                }
                if (channel->voiceAttr.mask) {
                    SpuSetVoiceAttr(&channel->voiceAttr);
                    channel->voiceAttr.mask = 0;
                }
                active ^= mask;
            }
            mask <<= 1;
            channel++;
        } while (active);
    }
    if (voices) {
        SpuSetKey(SPU_ON, voices);
    }
}

void AkaoUpdateKeysOff(void) {
    AkaoChannel* channel;
    u32 active;
    u32 mask;
    u32 voices;

    voices = 0;
    active = ((g_AkaoConfig->sfxActiveMask & AKAO_VOICES_SFX) ^ AKAO_VOICES_ALL) & g_AkaoConfig->activeMask;
    if (active) {
        channel = g_Channels;
        mask = 1;
        do {
            if (active & mask) {
                if (channel->keyOff) {
                    voices |= mask;
                    channel->keyOff = 0;
                }
                active ^= mask;
            }
            mask <<= 1;
            channel++;
        } while (active);
    }
    active = g_AkaoConfig->sfxActiveMask;
    if (active) {
        channel = &g_Channels[AKAO_FIRST_SFX_CHANNEL];
        mask = 1 << AKAO_FIRST_SFX_VOICE;
        do {
            if (active & mask) {
                if (channel->keyOff) {
                    voices |= mask;
                    channel->keyOff = 0;
                }
                active ^= mask;
            }
            mask <<= 1;
            channel++;
        } while (active);
    }
    if (voices) {
        SpuSetKey(SPU_OFF, voices);
    }
}

void AkaoUpdateNoiseVoices(void) {
    u32 voices;

    voices = ((g_AkaoConfig->sfxActiveMask & AKAO_VOICES_SFX) ^ AKAO_VOICES_ALL) & g_AkaoConfig->activeMask &
             g_AkaoConfig->noiseMask;
    voices |= g_AkaoConfig->sfxActiveMask & g_AkaoConfig->sfxNoiseMask;
    SpuSetNoiseVoice(SPU_ON, voices);
    SpuSetNoiseVoice(SPU_OFF, voices ^ AKAO_VOICES_ALL);
}

void AkaoUpdateReverbVoices(void) {
    u32 voices;

    voices = ((g_AkaoConfig->sfxActiveMask & AKAO_VOICES_SFX) ^ AKAO_VOICES_ALL) & g_AkaoConfig->activeMask &
             g_AkaoConfig->reverbMask;
    voices |= g_AkaoConfig->sfxActiveMask & g_AkaoConfig->sfxReverbMask;
    SpuSetReverbVoice(SPU_ON, voices);
    SpuSetReverbVoice(SPU_OFF, voices ^ AKAO_VOICES_ALL);
}

void AkaoUpdatePitchLfoVoices(void) {
    u32 voices;

    voices = ((g_AkaoConfig->sfxActiveMask & AKAO_VOICES_SFX) ^ AKAO_VOICES_ALL) & g_AkaoConfig->activeMask &
             g_AkaoConfig->pitchLfoMask;
    voices |= g_AkaoConfig->sfxActiveMask & g_AkaoConfig->sfxPitchLfoMask;
    SpuSetPitchLFOVoice(SPU_ON, voices);
    SpuSetPitchLFOVoice(SPU_OFF, voices ^ AKAO_VOICES_ALL);
}

// Root counter 2 interrupt handler: runs one sequencer update per elapsed tick.
void AkaoMain(void) {
    u16 hcount;
    u16 ticks;

    hcount = VSync(1);
    if (hcount < g_AkaoLastHcount) {
        g_AkaoLastHcount = 0;
    }
    ticks = (hcount - g_AkaoLastHcount) / AKAO_HCOUNT_PER_TICK;
    if (ticks == 0 || ticks > AKAO_MAX_TICKS) {
        ticks = 1;
    }
    g_AkaoLastHcount = hcount;
    while (ticks) {
        ticks--;
        AkaoMainUpdate();
    }
    g_AkaoConfig->updateTime = VSync(1) - hcount;
}

// One sequencer tick: sends the keys on of the previous tick, advances the music and the sound effect channels, runs
// the queued commands, then sends the keys off and works out the new pitches and volumes.
void AkaoMainUpdate(void) {
    AkaoChannel* channel;
    u32 active;
    u16 length;

    AkaoUpdateKeysOn();

    active = g_AkaoConfig->activeMask;
    if (active) {
        if (g_AkaoConfig->fastForward || ((g_AkaoConfig->tempoUpdate += FIXED_HI(g_AkaoConfig->tempo)) & 0xFFFF0000)) {
            g_AkaoConfig->tempoUpdate &= 0xFFFF;
            channel = g_Channels;
            g_AkaoChannelMask = 1;
            do {
                if (active & g_AkaoChannelMask) {
                    length = channel->length - AKAO_LENGTH(1, 1);
                    channel->length = length;
                    if (!(length & 0xFF)) {
                        AkaoExecuteSequence(channel);
                    } else if (!(length & 0xFF00)) {
                        channel->length = length | AKAO_LENGTH(0, 1);
                        channel->keyOff = 1;
                        channel->keyed = 0;
                    }
                    AkaoUpdateSlideAndDelay(channel);
                    active ^= g_AkaoChannelMask;
                }
                channel++;
                g_AkaoChannelMask <<= 1;
            } while (active);
            AkaoUpdateMusicSlides();
            if (g_AkaoConfig->ticksPerBeat) {
                if (++g_AkaoConfig->tickCur == g_AkaoConfig->ticksPerBeat) {
                    g_AkaoConfig->tickCur = 0;
                    if (++g_AkaoConfig->beatCur == g_AkaoConfig->beatsPerMeasure) {
                        g_AkaoConfig->beatCur = 0;
                        g_AkaoConfig->measureNumber++;
                    }
                }
            }
        }
    }

    active = g_AkaoConfig->sfxActiveMask;
    if (active) {
        g_AkaoConfig->sfxTempoUpdate += FIXED_HI(g_AkaoConfig->sfxTempo);
        if (g_AkaoConfig->sfxTempoUpdate & 0xFFFF0000) {
            g_AkaoConfig->sfxTempoUpdate &= 0xFFFF;
            g_AkaoChannelMask = 1 << AKAO_FIRST_SFX_VOICE;
            channel = &g_Channels[AKAO_FIRST_SFX_CHANNEL];
            do {
                if (active & g_AkaoChannelMask) {
                    if (!(g_AkaoConfig->controlFlags & AKAO_CONTROL_PAUSE_SFX) ||
                        channel->playingType == AKAO_MENU) {
                        channel->sfxTicks++;
                        length = channel->length - AKAO_LENGTH(1, 1);
                        channel->length = length;
                        if (!(length & 0xFF)) {
                            AkaoExecuteSequence(channel);
                        } else if (!(length & 0xFF00)) {
                            channel->length = length | AKAO_LENGTH(0, 1);
                            channel->keyOff = 1;
                            channel->keyed = 0;
                        }
                        AkaoUpdateSlideAndDelay(channel);
                    }
                    active ^= g_AkaoChannelMask;
                }
                channel++;
                g_AkaoChannelMask <<= 1;
            } while (active);
        }
    }

    if (!g_AkaoMutex) {
        AkaoExecuteCommandsQueue();
    }
    AkaoUpdateKeysOff();
    AkaoUpdatePitchAndVol();
}

u8 AkaoReadSequenceByte(AkaoChannel* channel) { return *channel->akaoSequencePointer++; }

// Runs the opcodes of a channel up to its next note or rest, and starts that.
void AkaoExecuteSequence(AkaoChannel* channel) {
    AkaoDrumKey* drum;
    u32 opcode;
    u32 value;
    u32 next;
    u32 amplitude;
    u32 base;
    u16 length;
    u16 octave;
    u16 note;
    u8 key;

    do {
        key = *channel->akaoSequencePointer++;
        opcode = key;
        if (opcode >= AKAO_OP_FINISH_CHANNEL) {
            g_AkaoOpcodeHandler[opcode - AKAO_OP_FINISH_CHANNEL](channel);
        } else {
            break;
        }
    } while (opcode != AKAO_OP_FINISH_CHANNEL && opcode != AKAO_OP_MUTE_MUSIC);
    if (opcode == AKAO_OP_FINISH_CHANNEL || opcode == AKAO_OP_MUTE_MUSIC) {
        return;
    }

    next = AkaoGetNextNote(channel);
    length = channel->length;
    if (length & 0xFF) {
        if (next >= AKAO_OP_REST ||
            (next < AKAO_OP_TIE && !(channel->sfxMask & (AKAO_SFX_LEGATO | AKAO_SFX_FULL_LENGTH)))) {
            channel->length = length - AKAO_LENGTH(0, 2);
        }
    } else {
        length = g_AkaoLengthTable[(u8)(opcode % 11)];
        if ((next < AKAO_OP_TIE || next >= AKAO_OP_REST) &&
            !(channel->sfxMask & (AKAO_SFX_LEGATO | AKAO_SFX_FULL_LENGTH))) {
            length -= AKAO_LENGTH(0, 2);
        }
        channel->length = length;
    }
    channel->lengthStored = channel->length & 0xFF;

    if (key >= AKAO_OP_REST) {
        channel->sfxMask &= ~AKAO_SFX_LEGATO_PREV;
        return;
    }
    if (key < AKAO_OP_TIE) {
        key /= 11;
        if (channel->updateFlags & AKAO_UPDATE_DRUM_MODE) {
            channel->keyOn = 1;
            drum = channel->drumKeys;
            drum += key % 12;
            if (drum->instrument != channel->currentInstrument) {
                channel->currentInstrument = drum->instrument;
                channel->voiceAttr.addr = g_AkaoInstrument[drum->instrument].addr;
                channel->voiceAttr.ar = g_AkaoInstrument[drum->instrument].ar;
                channel->voiceAttr.dr = g_AkaoInstrument[drum->instrument].dr;
                channel->voiceAttr.sl = g_AkaoInstrument[drum->instrument].sl;
                channel->voiceAttr.sr = g_AkaoInstrument[drum->instrument].sr;
                channel->voiceAttr.rr = g_AkaoInstrument[drum->instrument].rr;
                channel->voiceAttr.a_mode = g_AkaoInstrument[drum->instrument].aMode;
                channel->voiceAttr.s_mode = g_AkaoInstrument[drum->instrument].sMode;
                channel->voiceAttr.r_mode = g_AkaoInstrument[drum->instrument].rMode;
                channel->voiceAttr.mask |= AKAO_UPDATE_SPU_BASE;
            }
            value = g_AkaoInstrument[drum->instrument].pitch[drum->key % 12];
            octave = drum->key / 12;
            if (octave >= 7) {
                value <<= octave - 6;
            } else if (octave < 6) {
                value >>= 6 - octave;
            }
            channel->volumeLevel = (drum->volume[0] + (drum->volume[1] << 8)) << 16;
            channel->volPan = drum->pan << 8;
        } else {
            channel->key = key + channel->octave * 12;
            note = channel->key + channel->transpose;
            octave = note / 12;
            key = note % 12;
            if (!(channel->sfxMask & AKAO_SFX_LEGATO_PREV)) {
                channel->keyOn = 1;
                channel->pitchSlideStepsCur = 0;
            }
            value = g_AkaoInstrument[channel->currentInstrument].pitch[key];
            if (octave >= 7) {
                value <<= octave - 6;
            } else if (octave < 6) {
                value >>= 6 - octave;
            }
        }
        channel->keyed = 1;
        channel->voiceAttr.mask |= AKAO_UPDATE_SPU_VOICE | SPU_VOICE_PITCH;
        if (channel->fineTuning) {
            if (channel->fineTuning > 0) {
                value += (value * channel->fineTuning) >> 7;
            } else {
                value += (value * channel->fineTuning) >> 8;
            }
            value &= 0xFFFF;
        }
        channel->basePitch = value;
        if (channel->updateFlags & AKAO_UPDATE_VIBRATO) {
            amplitude = channel->vibratoDepth & 0x7F;
            if (channel->vibratoDepth & 0x80) {
                base = (amplitude * value) >> 7;
            } else {
                base = (amplitude * ((value * 15) >> 8)) >> 7;
            }
            channel->vibratoBase = base;
            channel->vibratoWave = g_AkaoWaveTableKey[channel->vibratoType];
            channel->vibratoDelayCur = channel->vibratoDelay;
            channel->vibratoRateCur = 1;
        }
        if (channel->updateFlags & AKAO_UPDATE_TREMOLO) {
            channel->tremoloWave = g_AkaoWaveTableKey[channel->tremoloType];
            channel->tremoloDelayCur = channel->tremoloDelay;
            channel->tremoloRateCur = 1;
        }
        if (channel->updateFlags & AKAO_UPDATE_PAN_LFO) {
            channel->panLfoWave = g_AkaoWaveTableKey[channel->panLfoType];
            channel->panLfoRateCur = 1;
        }
        channel->vibratoPitch = 0;
        channel->tremoloVol = 0;
        channel->panLfoVol = 0;
        channel->pitchSlide = 0;
    }

    channel->sfxMask = (channel->sfxMask & ~AKAO_SFX_LEGATO_PREV) | ((channel->sfxMask & AKAO_SFX_LEGATO) << 1);
    if (channel->keyAdd) {
        channel->key += channel->keyAdd;
        key = channel->key + channel->transpose;
        value = g_AkaoInstrument[channel->currentInstrument].pitch[key % 12] << 16;
        key /= 12;
        if (key >= 7) {
            value <<= key - 6;
        } else if (key < 6) {
            value >>= 6 - key;
        }
        channel->pitchSlideStepsCur = channel->pitchSlideSteps;
        channel->pitchSlideStep =
            (s32)(value - ((channel->basePitch << 16) + channel->pitchSlide)) / channel->pitchSlideStepsCur;
        channel->keyAdd = 0;
    }
}

// Follows the jumps and loops of the sequence to the next note, tie or rest without running it.
u8 AkaoGetNextNote(AkaoChannel* channel) {
    u8* sequence;
    u16 loopId;
    u16 param;

    sequence = channel->akaoSequencePointer;
    loopId = channel->loopId;
    while (1) {
        if (*sequence < AKAO_OP_FIRST_UNUSED) {
            if (*sequence >= AKAO_OP_REST) {
                channel->sfxMask &= ~(AKAO_SFX_LEGATO | AKAO_SFX_FULL_LENGTH);
            }
            return *sequence;
        }
        switch (*sequence) {
        case AKAO_OP_VIBRATO:
        case AKAO_OP_TREMOLO:
        case AKAO_OP_TEMPO_SLIDE:
        case AKAO_OP_REVERB_DEPTH_SLIDE:
            sequence += 4;
            break;
        case AKAO_OP_PITCH_BEND_SLIDE:
        case AKAO_OP_SET_VOL_SLIDE:
        case AKAO_OP_SET_PAN_SLIDE:
        case AKAO_OP_SET_VOICE_DR_SL:
        case AKAO_OP_SET_PAN_LFO:
        case AKAO_OP_TEMPO:
        case AKAO_OP_REVERB_DEPTH:
        case AKAO_OP_REVERB_PAN_SLIDE:
        case AKAO_OP_DRUM_MODE_ON:
        case AKAO_OP_TIME_SIGNATURE:
        case AKAO_OP_MEASURE_NUMBER:
            sequence += 3;
            break;
        case AKAO_OP_INC_OCTAVE:
        case AKAO_OP_DEC_OCTAVE:
        case AKAO_OP_RESET_ADSR:
        case AKAO_OP_VIBRATO_OFF:
        case AKAO_OP_TREMOLO_OFF:
        case AKAO_OP_PAN_LFO_OFF:
        case AKAO_OP_REVERB_ON:
        case AKAO_OP_REVERB_OFF:
        case AKAO_OP_NOISE_ON:
        case AKAO_OP_NOISE_OFF:
        case AKAO_OP_PITCH_LFO_ON:
        case AKAO_OP_PITCH_LFO_OFF:
        case AKAO_OP_LOOP_POINT:
        case AKAO_OP_LEGATO_ON:
        case AKAO_OP_FULL_LENGTH_ON:
        case AKAO_OP_SIDE_CHAIN_PITCH_ON:
        case AKAO_OP_SIDE_CHAIN_PITCH_OFF:
        case AKAO_OP_SIDE_CHAIN_VOL_ON:
        case AKAO_OP_SIDE_CHAIN_VOL_OFF:
        case AKAO_OP_DRUM_MODE_OFF:
        case AKAO_OP_MUTE_MUSIC:
            sequence++;
            break;
        case AKAO_OP_SFX_RESET:
        case AKAO_OP_LEGATO_OFF:
        case AKAO_OP_FULL_LENGTH_OFF:
            sequence++;
            channel->sfxMask &= ~(AKAO_SFX_LEGATO | AKAO_SFX_FULL_LENGTH);
            break;
        case AKAO_OP_JUMP_OR_FINISH:
            if (g_AkaoConfig->finishAtJump) {
                channel->sfxMask &= ~(AKAO_SFX_LEGATO | AKAO_SFX_FULL_LENGTH);
                return AKAO_OP_FINISH_CHANNEL;
            }
            // fallthrough
        case AKAO_OP_JUMP:
            sequence++;
            param = *sequence++;
            param += *sequence++ << 8;
            sequence += (s16)param;
            break;
        case AKAO_OP_JUMP_CONDITIONAL:
            sequence++;
            param = *sequence++;
            if (g_AkaoConfig->condition >= param) {
                param = *sequence++;
                param += *sequence++ << 8;
                sequence += (s16)param;
            } else {
                sequence += 2;
            }
            break;
        case AKAO_OP_LOAD_INSTRUMENT:
        case AKAO_OP_NEXT_NOTE_LENGTH:
        case AKAO_OP_MASTER_VOL:
        case AKAO_OP_SET_OCTAVE:
        case AKAO_OP_SET_VOL:
        case AKAO_OP_SET_PAN:
        case AKAO_OP_NOISE_CLOCK_FREQ:
        case AKAO_OP_SET_AR:
        case AKAO_OP_SET_DR:
        case AKAO_OP_SET_SL:
        case AKAO_OP_SET_SR:
        case AKAO_OP_SET_RR:
        case AKAO_OP_VIBRATO_DEPTH:
        case AKAO_OP_ATTACK_MODE:
        case AKAO_OP_TREMOLO_DEPTH:
        case AKAO_OP_SUSTAIN_MODE:
        case AKAO_OP_PAN_LFO_DEPTH:
        case AKAO_OP_RELEASE_MODE:
        case AKAO_OP_TRANSPOSE_ABSOLUTE:
        case AKAO_OP_TRANSPOSE_RELATIVE:
        case AKAO_OP_NOISE_SWITCH:
        case AKAO_OP_NOISE_TOGGLE_DELAYED:
        case AKAO_OP_PITCH_LFO_SWITCH:
        case AKAO_OP_PITCH_LFO_TOGGLE_DELAYED:
        case AKAO_OP_FINE_TUNING_ABSOLUTE:
        case AKAO_OP_FINE_TUNING_RELATIVE:
        case AKAO_OP_NEXT_NOTE_LENGTH_RELATIVE:
        case AKAO_OP_REVERB_PAN:
            sequence += 2;
            break;
        case AKAO_OP_LOOP_RETURN_TIMES:
            sequence++;
            if (*sequence == channel->loopTimes[loopId] + 1) {
                sequence++;
                loopId = (loopId - 1) & 3;
            } else {
                sequence = channel->loopPoint[loopId];
            }
            break;
        case AKAO_OP_LOOP_JUMP_TIMES:
            sequence++;
            if (*sequence == channel->loopTimes[loopId] + 1) {
                sequence++;
                param = *sequence++;
                param += *sequence++ << 8;
                loopId = (loopId - 1) & 3;
                sequence += (s16)param;
            } else {
                sequence = channel->loopPoint[loopId]; //! @bug skips back instead of over the jump
            }
            break;
        case AKAO_OP_LOOP_RETURN:
            sequence = channel->loopPoint[loopId];
            break;
        case AKAO_OP_FINISH_CHANNEL:
        default:
            channel->sfxMask &= ~(AKAO_SFX_LEGATO | AKAO_SFX_FULL_LENGTH);
            return AKAO_OP_FINISH_CHANNEL;
        }
    }
}

// Sequence opcodes, called through g_AkaoOpcodeHandler. The voice of the channel is in g_AkaoChannelMask.

void AkaoOp_E8_Tempo(AkaoChannel* track) {
    g_AkaoConfig->tempo = AkaoReadSequenceByte(track) << 16;
    g_AkaoConfig->tempo |= AkaoReadSequenceByte(track) << 24;
    g_AkaoConfig->tempoSlideSteps = 0;
}

void AkaoOp_E9_TempoSlide(AkaoChannel* track) {
    s32 tempo;

    if ((g_AkaoConfig->tempoSlideSteps = AkaoReadSequenceByte(track)) == 0) {
        g_AkaoConfig->tempoSlideSteps = 256;
    }
    tempo = AkaoReadSequenceByte(track) << 16;
    tempo |= AkaoReadSequenceByte(track) << 24;
    g_AkaoConfig->tempoSlideStep = (tempo - (g_AkaoConfig->tempo &= 0xFFFF0000)) / g_AkaoConfig->tempoSlideSteps;
}

void AkaoOp_EA_ReverbDepth(AkaoChannel* track) {
    s32 depth;

    depth = AkaoReadSequenceByte(track) << 16;
    depth |= AkaoReadSequenceByte(track) << 24;
    g_AkaoConfig->reverbDepthSlideSteps = 0;
    g_AkaoConfig->reverbDepth = depth;
    g_AkaoConfig->updateFlags |= AKAO_UPDATE_REVERB;
}

void AkaoOp_EB_ReverbDepthSlide(AkaoChannel* track) {
    s32 depth;

    if ((g_AkaoConfig->reverbDepthSlideSteps = AkaoReadSequenceByte(track)) == 0) {
        g_AkaoConfig->reverbDepthSlideSteps = 256;
    }
    depth = AkaoReadSequenceByte(track) << 16;
    depth += AkaoReadSequenceByte(track) << 24;
    g_AkaoConfig->reverbDepthSlideStep =
        (depth - (g_AkaoConfig->reverbDepth &= 0xFFFF0000)) / g_AkaoConfig->reverbDepthSlideSteps;
}

void AkaoOp_EC_ReverbPan(AkaoChannel* track) {
    g_AkaoConfig->reverbPan = AkaoReadSequenceByte(track) << 8;
    g_AkaoConfig->reverbPanSlideSteps = 0;
}

void AkaoOp_ED_ReverbPanSlide(AkaoChannel* track) {
    s32 pan;
    u16 currPan;

    if ((g_AkaoConfig->reverbPanSlideSteps = AkaoReadSequenceByte(track)) == 0) {
        g_AkaoConfig->reverbPanSlideSteps = 256;
    }
    pan = AkaoReadSequenceByte(track) << 8;
    g_AkaoConfig->reverbPan &= 0xFF00;
    currPan = g_AkaoConfig->reverbPan;
    g_AkaoConfig->reverbPanSlideStep = (pan - currPan) / g_AkaoConfig->reverbPanSlideSteps;
}

void AkaoOp_EE_Jump(AkaoChannel* track) {
    u16 offset;

    offset = AkaoReadSequenceByte(track);
    offset |= AkaoReadSequenceByte(track) << 8;
    track->akaoSequencePointer += (s16)offset;
}

void AkaoOp_EF_JumpConditional(AkaoChannel* track) {
    s32 condition;
    u16 offset;

    condition = AkaoReadSequenceByte(track);
    if (g_AkaoConfig->condition >= condition) {
        offset = AkaoReadSequenceByte(track);
        offset |= AkaoReadSequenceByte(track) << 8;
        track->akaoSequencePointer += (s16)offset;
    } else {
        track->akaoSequencePointer += 2;
    }
}

void AkaoOp_F0_JumpOrFinish(AkaoChannel* track) {
    u16 offset;

    if (g_AkaoConfig->finishAtJump) {
        g_AkaoConfig->activeMask &= ~g_AkaoChannelMask;
    } else {
        offset = AkaoReadSequenceByte(track);
        offset |= AkaoReadSequenceByte(track) << 8;
        track->akaoSequencePointer += (s16)offset;
    }
}

void AkaoOp_A3_MasterVol(AkaoChannel* track) {
    track->volumeMultiplier = AkaoReadSequenceByte(track);
    track->voiceAttr.mask |= AKAO_UPDATE_SPU_VOICE;
}

void AkaoOp_A8_SetVol(AkaoChannel* track) {
    track->volumeLevel = (s8)AkaoReadSequenceByte(track) << 23;
    track->volSlideSteps = 0;
    track->voiceAttr.mask |= AKAO_UPDATE_SPU_VOICE;
}

void AkaoOp_A9_SetVolSlide(AkaoChannel* track) {
    s32 volume;

    if ((track->volSlideSteps = AkaoReadSequenceByte(track)) == 0) {
        track->volSlideSteps = 256;
    }
    volume = (s8)AkaoReadSequenceByte(track) << 23;
    track->volSlideStep = (volume - (track->volumeLevel &= 0xFFFF0000)) / track->volSlideSteps;
}

void AkaoOp_AA_SetPan(AkaoChannel* track) {
    track->volPan = AkaoReadSequenceByte(track) << 8;
    track->volPanSlideSteps = 0;
    track->voiceAttr.mask |= AKAO_UPDATE_SPU_VOICE;
}

void AkaoOp_AB_SetPanSlide(AkaoChannel* track) {
    s32 pan;
    u16 currPan;

    if ((track->volPanSlideSteps = AkaoReadSequenceByte(track)) == 0) {
        track->volPanSlideSteps = 256;
    }
    pan = AkaoReadSequenceByte(track) << 8;
    track->volPan &= 0xFF00;
    currPan = track->volPan;
    track->volPanSlideStep = (pan - currPan) / track->volPanSlideSteps;
}

void AkaoOp_A5_SetOctave(AkaoChannel* track) { track->octave = AkaoReadSequenceByte(track); }

void AkaoOp_A6_IncOctave(AkaoChannel* track) { track->octave = (track->octave + 1) & 0xF; }

void AkaoOp_A7_DecOctave(AkaoChannel* track) { track->octave = (track->octave - 1) & 0xF; }

void AkaoOp_A1_LoadInstrument(AkaoChannel* track) {
    u32 id;

    id = track->currentInstrument = AkaoReadSequenceByte(track);
    if (track->keyed) {
        track->voiceAttr.loop_addr = g_AkaoInstrument[id].addr;
        track->voiceAttr.mask |= SPU_VOICE_LSAX;
    }
    track->voiceAttr.addr = g_AkaoInstrument[id].addr;
    track->voiceAttr.ar = g_AkaoInstrument[id].ar;
    track->voiceAttr.dr = g_AkaoInstrument[id].dr;
    track->voiceAttr.sl = g_AkaoInstrument[id].sl;
    track->voiceAttr.sr = g_AkaoInstrument[id].sr;
    track->voiceAttr.rr = g_AkaoInstrument[id].rr;
    track->voiceAttr.a_mode = g_AkaoInstrument[id].aMode;
    track->voiceAttr.s_mode = g_AkaoInstrument[id].sMode;
    track->voiceAttr.r_mode = g_AkaoInstrument[id].rMode;
    track->voiceAttr.mask |= AKAO_UPDATE_SPU_BASE;
}

void AkaoOp_B3_ResetAdsr(AkaoChannel* track) {
    u16 id;

    id = track->currentInstrument;
    track->voiceAttr.ar = g_AkaoInstrument[id].ar;
    track->voiceAttr.dr = g_AkaoInstrument[id].dr;
    track->voiceAttr.sl = g_AkaoInstrument[id].sl;
    track->voiceAttr.sr = g_AkaoInstrument[id].sr;
    track->voiceAttr.rr = g_AkaoInstrument[id].rr;
    track->voiceAttr.a_mode = g_AkaoInstrument[id].aMode;
    track->voiceAttr.s_mode = g_AkaoInstrument[id].sMode;
    track->voiceAttr.r_mode = g_AkaoInstrument[id].rMode;
    track->voiceAttr.mask |= AKAO_UPDATE_SPU_ADSR;
}

void AkaoOp_C0_TransposeAbsolute(AkaoChannel* track) { track->transpose = (s8)AkaoReadSequenceByte(track); }

void AkaoOp_C1_TransposeRelative(AkaoChannel* track) { track->transpose += (s8)AkaoReadSequenceByte(track); }

void AkaoOp_A4_PitchBendSlide(AkaoChannel* track) {
    if ((track->pitchSlideSteps = AkaoReadSequenceByte(track)) == 0) {
        track->pitchSlideSteps = 256;
    }
    track->keyAdd = (s8)AkaoReadSequenceByte(track);
}

void AkaoOp_D8_FineTuningAbsolute(AkaoChannel* track) { track->fineTuning = (s8)AkaoReadSequenceByte(track); }

void AkaoOp_D9_FineTuningRelative(AkaoChannel* track) { track->fineTuning += (s8)AkaoReadSequenceByte(track); }

void AkaoOp_B4_Vibrato(AkaoChannel* track) {
    s32 depth;
    s32 pitch;
    s32 amplitude;
    s32 base;

    track->updateFlags |= AKAO_UPDATE_VIBRATO;
    if (track->playingType != AKAO_MUSIC) {
        track->vibratoDelay = 0;
        depth = AkaoReadSequenceByte(track);
        if (depth) {
            track->vibratoDepth = depth;
        }
    } else {
        track->vibratoDelay = AkaoReadSequenceByte(track);
    }
    if ((track->vibratoRate = AkaoReadSequenceByte(track)) == 0) {
        track->vibratoRate = 256;
    }
    track->vibratoType = AkaoReadSequenceByte(track);
    pitch = (u16)track->basePitch;
    amplitude = track->vibratoDepth & 0x7F;
    if (track->vibratoDepth & 0x80) {
        base = (amplitude * pitch) >> 7;
    } else {
        base = (amplitude * ((pitch * 15) >> 8)) >> 7;
    }
    track->vibratoBase = base;
    track->vibratoWave = g_AkaoWaveTableKey[track->vibratoType];
    track->vibratoDelayCur = track->vibratoDelay;
    track->vibratoRateCur = 1;
}

void AkaoOp_B5_VibratoDepth(AkaoChannel* track) {
    s32 pitch;
    u16 depth;
    s32 amplitude;
    s32 base;

    depth = AkaoReadSequenceByte(track);
    track->vibratoDepth = depth;
    pitch = track->basePitch;
    amplitude = depth & 0x7F;
    if (depth & 0x80) {
        base = (amplitude * pitch) >> 7;
    } else {
        base = (amplitude * ((pitch * 15) >> 8)) >> 7;
    }
    track->vibratoBase = base;
}

void AkaoOp_B6_VibratoOff(AkaoChannel* track) {
    track->vibratoPitch = 0;
    track->updateFlags &= (u16)~AKAO_UPDATE_VIBRATO;
    track->voiceAttr.mask |= SPU_VOICE_PITCH;
}

void AkaoOp_B8_Tremolo(AkaoChannel* track) {
    s32 depth;

    track->updateFlags |= AKAO_UPDATE_TREMOLO;
    if (track->playingType != AKAO_MUSIC) {
        track->tremoloDelay = 0;
        depth = AkaoReadSequenceByte(track);
        if (depth) {
            track->tremoloDepth = depth;
        }
    } else {
        track->tremoloDelay = AkaoReadSequenceByte(track);
    }
    if ((track->tremoloRate = AkaoReadSequenceByte(track)) == 0) {
        track->tremoloRate = 256;
    }
    track->tremoloType = AkaoReadSequenceByte(track);
    track->tremoloWave = g_AkaoWaveTableKey[track->tremoloType];
    track->tremoloDelayCur = track->tremoloDelay;
    track->tremoloRateCur = 1;
}

void AkaoOp_B9_TremoloDepth(AkaoChannel* track) { track->tremoloDepth = AkaoReadSequenceByte(track); }

void AkaoOp_BA_TremoloOff(AkaoChannel* track) {
    track->tremoloVol = 0;
    track->updateFlags &= (u16)~AKAO_UPDATE_TREMOLO;
    track->voiceAttr.mask |= AKAO_UPDATE_SPU_VOICE;
}

void AkaoOp_BC_SetPanLfo(AkaoChannel* track) {
    track->updateFlags |= AKAO_UPDATE_PAN_LFO;
    if ((track->panLfoRate = AkaoReadSequenceByte(track)) == 0) {
        track->panLfoRate = 256;
    }
    track->panLfoType = AkaoReadSequenceByte(track);
    track->panLfoWave = g_AkaoWaveTableKey[track->panLfoType];
    track->panLfoRateCur = 1;
}

void AkaoOp_BD_PanLfoDepth(AkaoChannel* track) { track->panLfoDepth = AkaoReadSequenceByte(track) >> 1; }

void AkaoOp_BE_PanLfoOff(AkaoChannel* track) {
    track->panLfoVol = 0;
    track->updateFlags &= (u16)~AKAO_UPDATE_PAN_LFO;
    track->voiceAttr.mask |= AKAO_UPDATE_SPU_VOICE;
}

inline void AkaoOp_C4_NoiseOn(AkaoChannel* track) {
    if (track->playingType == AKAO_MUSIC) {
        g_AkaoConfig->noiseMask |= g_AkaoChannelMask;
    } else {
        g_AkaoConfig->sfxNoiseMask |= g_AkaoChannelMask;
    }
    g_AkaoConfig->updateFlags |= AKAO_UPDATE_NOISE_CLOCK;
    AkaoUpdateNoiseVoices();
}

inline void AkaoOp_C5_NoiseOff(AkaoChannel* track) {
    if (track->playingType == AKAO_MUSIC) {
        g_AkaoConfig->noiseMask &= g_AkaoChannelMask ^ AKAO_VOICES_ALL;
    } else {
        g_AkaoConfig->sfxNoiseMask &= g_AkaoChannelMask ^ AKAO_VOICES_ALL;
    }
    g_AkaoConfig->updateFlags |= AKAO_UPDATE_NOISE_CLOCK;
    AkaoUpdateNoiseVoices();
    track->noiseSwitchDelay = 0;
}

inline void AkaoOp_C6_PitchLfoOn(AkaoChannel* track) {
    if (track->playingType == AKAO_MUSIC) {
        g_AkaoConfig->pitchLfoMask |= g_AkaoChannelMask;
    } else {
        g_AkaoConfig->sfxPitchLfoMask |= g_AkaoChannelMask;
    }
    AkaoUpdatePitchLfoVoices();
}

inline void AkaoOp_C7_PitchLfoOff(AkaoChannel* track) {
    if (track->playingType == AKAO_MUSIC) {
        g_AkaoConfig->pitchLfoMask &= g_AkaoChannelMask ^ AKAO_VOICES_ALL;
    } else {
        g_AkaoConfig->sfxPitchLfoMask &= g_AkaoChannelMask ^ AKAO_VOICES_ALL;
    }
    AkaoUpdatePitchLfoVoices();
    track->pitchLfoSwitchDelay = 0;
}

void AkaoOp_C2_ReverbOn(AkaoChannel* track) {
    if (track->playingType == AKAO_MUSIC) {
        g_AkaoConfig->reverbMask |= g_AkaoChannelMask;
    } else {
        g_AkaoConfig->sfxReverbMask |= g_AkaoChannelMask;
    }
    AkaoUpdateReverbVoices();
}

inline void AkaoOp_C3_ReverbOff(AkaoChannel* track) {
    if (track->playingType == AKAO_MUSIC) {
        g_AkaoConfig->reverbMask &= g_AkaoChannelMask ^ AKAO_VOICES_ALL;
    } else {
        g_AkaoConfig->sfxReverbMask &= g_AkaoChannelMask ^ AKAO_VOICES_ALL;
    }
    AkaoUpdateReverbVoices();
}

void AkaoOp_CC_LegatoOn(AkaoChannel* track) { track->sfxMask = AKAO_SFX_LEGATO; }

void AkaoOp_CD_LegatoOff(AkaoChannel* track) {}

void AkaoOp_D0_FullLengthOn(AkaoChannel* track) { track->sfxMask = AKAO_SFX_FULL_LENGTH; }

void AkaoOp_D1_FullLengthOff(AkaoChannel* track) {}

void AkaoOp_AC_NoiseClockFreq(AkaoChannel* track) {
    u32 freq;

    freq = AkaoReadSequenceByte(track);
    if (track->playingType == AKAO_MUSIC) {
        if (freq & 0xC0) {
            g_AkaoConfig->noiseClock = (g_AkaoConfig->noiseClock + (freq & 0x3F)) & 0x3F;
        } else {
            g_AkaoConfig->noiseClock = freq;
        }
    } else {
        if (freq & 0xC0) {
            g_AkaoConfig->sfxNoiseClock = (g_AkaoConfig->sfxNoiseClock + (freq & 0x3F)) & 0x3F;
        } else {
            g_AkaoConfig->sfxNoiseClock = freq;
        }
    }
    g_AkaoConfig->updateFlags |= AKAO_UPDATE_NOISE_CLOCK;
}

void AkaoOp_AD_SetAr(AkaoChannel* track) {
    track->voiceAttr.ar = AkaoReadSequenceByte(track);
    track->voiceAttr.mask |= SPU_VOICE_ADSR_AMODE | SPU_VOICE_ADSR_AR;
}

void AkaoOp_AE_SetDr(AkaoChannel* track) {
    track->voiceAttr.dr = AkaoReadSequenceByte(track);
    track->voiceAttr.mask |= SPU_VOICE_ADSR_DR;
}

void AkaoOp_AF_SetSl(AkaoChannel* track) {
    track->voiceAttr.sl = AkaoReadSequenceByte(track);
    track->voiceAttr.mask |= SPU_VOICE_ADSR_SL;
}

void AkaoOp_B1_SetSr(AkaoChannel* track) {
    track->voiceAttr.sr = AkaoReadSequenceByte(track);
    track->voiceAttr.mask |= SPU_VOICE_ADSR_SMODE | SPU_VOICE_ADSR_SR;
}

void AkaoOp_B2_SetRr(AkaoChannel* track) {
    track->voiceAttr.rr = AkaoReadSequenceByte(track);
    track->voiceAttr.mask |= SPU_VOICE_ADSR_RMODE | SPU_VOICE_ADSR_RR;
}

void AkaoOp_B7_AttackMode(AkaoChannel* track) {
    track->voiceAttr.a_mode = AkaoReadSequenceByte(track);
    track->voiceAttr.mask |= SPU_VOICE_ADSR_AMODE;
}

void AkaoOp_BB_SustainMode(AkaoChannel* track) {
    track->voiceAttr.s_mode = AkaoReadSequenceByte(track);
    track->voiceAttr.mask |= SPU_VOICE_ADSR_SMODE;
}

void AkaoOp_BF_ReleaseMode(AkaoChannel* track) {
    track->voiceAttr.r_mode = AkaoReadSequenceByte(track);
    track->voiceAttr.mask |= SPU_VOICE_ADSR_RMODE;
}

void AkaoOp_C8_LoopPoint(AkaoChannel* track) {
    track->loopId = (track->loopId + 1) & 3;
    track->loopPoint[track->loopId] = track->akaoSequencePointer;
    track->loopTimes[track->loopId] = 0;
}

void AkaoOp_C9_LoopReturnTimes(AkaoChannel* track) {
    u16 times;

    times = AkaoReadSequenceByte(track);
    if (times == 0) {
        times = 256;
    }
    if (++track->loopTimes[track->loopId] != times) {
        track->akaoSequencePointer = track->loopPoint[track->loopId];
    } else {
        track->loopId = (track->loopId - 1) & 3;
    }
}

void AkaoOp_F1_LoopJumpTimes(AkaoChannel* track) {
    u16 times;
    u16 offset;

    times = AkaoReadSequenceByte(track);
    if (times == 0) {
        times = 256;
    }
    if (track->loopTimes[track->loopId] + 1 != times) {
        track->akaoSequencePointer += 2;
    } else {
        offset = AkaoReadSequenceByte(track);
        offset |= AkaoReadSequenceByte(track) << 8;
        track->akaoSequencePointer += (s16)offset;
    }
}

void AkaoOp_CA_LoopReturn(AkaoChannel* track) {
    track->loopTimes[track->loopId]++;
    track->akaoSequencePointer = track->loopPoint[track->loopId];
}

void AkaoOp_A2_NextNoteLength(AkaoChannel* track) {
    u16 length;

    length = AkaoReadSequenceByte(track);
    track->length = AKAO_LENGTH(length, length);
}

void AkaoOp_DA_NextNoteLengthRelative(AkaoChannel* track) {
    s16 length;

    length = (s8)AkaoReadSequenceByte(track) + track->lengthStored;
    if (length < 1) {
        length = 1;
    } else if (length > 255) {
        length = 255;
    }
    track->length = AKAO_LENGTH(length, length);
}

void AkaoOp_F2_DrumModeOn(AkaoChannel* track) {
    u16 offset;

    offset = AkaoReadSequenceByte(track);
    offset |= AkaoReadSequenceByte(track) << 8;
    track->drumKeys = (AkaoDrumKey*)(track->akaoSequencePointer + (s16)offset);
    track->updateFlags |= AKAO_UPDATE_DRUM_MODE;
}

void AkaoOp_F3_DrumModeOff(AkaoChannel* track) { track->updateFlags &= (u16)~AKAO_UPDATE_DRUM_MODE; }

void AkaoOp_FD_TimeSignature(AkaoChannel* track) {
    g_AkaoConfig->ticksPerBeat = AkaoReadSequenceByte(track);
    g_AkaoConfig->beatsPerMeasure = AkaoReadSequenceByte(track);
    g_AkaoConfig->tickCur = 0;
    g_AkaoConfig->beatCur = 0;
}

void AkaoOp_FE_MeasureNumber(AkaoChannel* track) {
    g_AkaoConfig->measureNumber = AkaoReadSequenceByte(track);
    g_AkaoConfig->measureNumber |= AkaoReadSequenceByte(track) << 8;
}

void AkaoOp_F4_MuteMusic(AkaoChannel* track) { g_AkaoConfig->muteMusic = 1; }

void AkaoOp_B0_SetVoiceDrSl(AkaoChannel* track) {
    track->voiceAttr.dr = AkaoReadSequenceByte(track);
    track->voiceAttr.sl = AkaoReadSequenceByte(track);
    track->voiceAttr.mask |= SPU_VOICE_ADSR_DR | SPU_VOICE_ADSR_SL;
}

void AkaoOp_CE_NoiseSwitch(AkaoChannel* track) {
    u16 delay;

    delay = AkaoReadSequenceByte(track);
    track->noiseSwitchDelay = delay ? delay + 1 : 257;
    AkaoOp_C4_NoiseOn(track);
}

void AkaoOp_CF_NoiseToggleDelayed(AkaoChannel* track) {
    u16 delay;

    delay = AkaoReadSequenceByte(track);
    track->noiseSwitchDelay = delay ? delay + 1 : 257;
}

void AkaoOp_D2_FrequencyModulationSwitch(AkaoChannel* track) {
    u16 delay;

    delay = AkaoReadSequenceByte(track);
    track->pitchLfoSwitchDelay = delay ? delay + 1 : 257;
    AkaoOp_C6_PitchLfoOn(track);
}

void AkaoOp_D3_FrequencyModulationToggleDelayed(AkaoChannel* track) {
    u16 delay;

    delay = AkaoReadSequenceByte(track);
    track->pitchLfoSwitchDelay = delay ? delay + 1 : 257;
}

void AkaoOp_CB_SfxReset(AkaoChannel* track) {
    track->updateFlags &= (u16)~AKAO_UPDATE_LFO_MASK;
    AkaoOp_C5_NoiseOff(track);
    AkaoOp_C7_PitchLfoOff(track);
    AkaoOp_C3_ReverbOff(track);
    track->sfxMask &= ~(AKAO_SFX_LEGATO | AKAO_SFX_FULL_LENGTH);
}

void AkaoOp_D4_SideChainPitchOn(AkaoChannel* track) { track->updateFlags |= AKAO_UPDATE_SIDE_CHAIN_PITCH; }

void AkaoOp_D5_SideChainPitchOff(AkaoChannel* track) { track->updateFlags &= (u16)~AKAO_UPDATE_SIDE_CHAIN_PITCH; }

void AkaoOp_D6_SideChainVolOn(AkaoChannel* track) { track->updateFlags |= AKAO_UPDATE_SIDE_CHAIN_VOL; }

void AkaoOp_D7_SideChainVolOff(AkaoChannel* track) { track->updateFlags &= (u16)~AKAO_UPDATE_SIDE_CHAIN_VOL; }

inline void AkaoOp_A0_FinishChannel(AkaoChannel* track) {
    u32 mask;

    if (track->playingType == AKAO_MUSIC) {
        mask = g_AkaoChannelMask ^ AKAO_VOICES_ALL;
        if ((g_AkaoConfig->activeMask &= mask) == 0) {
            g_AkaoConfig->musicId = AKAO_NO_MUSIC;
        }
        g_AkaoConfig->noiseMask &= mask;
        g_AkaoConfig->reverbMask &= mask;
        g_AkaoConfig->pitchLfoMask &= mask;
    } else {
        mask = g_AkaoChannelMask ^ AKAO_VOICES_SFX;
        g_AkaoConfig->sfxActiveMask &= mask;
        g_AkaoConfig->sfxNoiseMask &= mask;
        g_AkaoConfig->sfxReverbMask &= mask;
        g_AkaoConfig->sfxPitchLfoMask &= mask;
    }
    g_AkaoConfig->updateFlags |= AKAO_UPDATE_NOISE_CLOCK;
    AkaoUpdateNoiseVoices();
    AkaoUpdateReverbVoices();
    AkaoUpdatePitchLfoVoices();
}

void AkaoOp_Null(AkaoChannel* track) { AkaoOp_A0_FinishChannel(track); }
