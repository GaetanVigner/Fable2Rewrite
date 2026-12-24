// Fable II's bindings to Any360's engine natives (layer/engines): Lionhead's Huffman texture decoders and the noise
// shaping block of its audio decoder; the envelope follower and the clamp of its dynamics processor.
#include "any360/host/engine_natives.h"

constexpr any360::host::rexglue::engines::LionheadHuffmanBuild kHuffman{
    {0x83491BCC, 0x834BEA44, 0x83491F10, 0x83491E10, 0x83491F70, 0x834BE188, 0x83316898, 0x833162E0},
    {0x82B8E744, 0x82B8E94C, 0x82B8E988, 0x82B8EAE0}, 308, 0x3D8};
ANY360_ENGINE_BIND_LIONHEAD_HUFFMAN_DXT1(82B8C1C8, kHuffman)
ANY360_ENGINE_BIND_LIONHEAD_HUFFMAN_ALPHA(82B8D010, kHuffman)

constexpr any360::engines::lionhead::NoiseShapingBuild kNoiseShaping{0x82000DE0, 0x82000CB0, 0x82000CA8, 0x82000D30,
                                                                     0x82000D28, 0x8200DD98, 0x82000C0C};
ANY360_ENGINE_BIND_LIONHEAD_NOISE_SHAPE_BLOCK(82C60180, kNoiseShaping)

constexpr any360::engines::lionhead::DynamicsBuild kDynamics{0x8200DE18, 0x82000C0C, 0x82000CB0};
ANY360_ENGINE_BIND_LIONHEAD_ENVELOPE(82C613D0, kDynamics)
ANY360_ENGINE_BIND_LIONHEAD_CLAMP(82C5F2D8)
