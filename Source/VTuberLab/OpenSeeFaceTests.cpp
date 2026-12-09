#include "Misc/AutomationTest.h"
#include "Tracking/Serialization/OpenSeeFacePacketParser.h"
#include <limits>

#if WITH_DEV_AUTOMATION_TESTS
namespace
{
template<typename T> void WriteValue(TArray<uint8>& Packet, int32 Offset, T Value)
{
    FMemory::Memcpy(Packet.GetData() + Offset, &Value, sizeof(T));
}
TArray<uint8> MakeFacePacket()
{
    // Independent wire offsets from OpenSeeFace facetracker.py (1785 bytes).
    TArray<uint8> Packet;
    Packet.SetNumZeroed(1785);
    WriteValue(Packet, 0, 123.0);
    WriteValue(Packet, 8, int32(0));
    WriteValue(Packet, 12, 640.f);
    WriteValue(Packet, 16, 480.f);
    WriteValue(Packet, 20, 0.8f); // right eye open
    WriteValue(Packet, 24, 0.25f); // left eye open
    Packet[28] = 1;
    WriteValue(Packet, 49, -180.f);
    WriteValue(Packet, 53, -20.f);
    WriteValue(Packet, 57, 90.f);
    WriteValue(Packet, 1729 + 8 * 4, 0.4f);
    WriteValue(Packet, 1729 + 10 * 4, 0.8f);
    WriteValue(Packet, 1729 + 12 * 4, 0.7f);
    return Packet;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVTuberExpressionsTest, "VTuber.OpenSeeFace.Expressions",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FVTuberExpressionsTest::RunTest(const FString& Parameters)
{
    auto Packet = MakeFacePacket();
    FVTuberFaceFrame Frame;
    TestTrue(TEXT("Valid packet"), FOpenSeeFacePacketParser::ParseFirstFace(Packet, Frame));
    TestTrue(TEXT("Face tracked"), Frame.bHasFace);
    TestEqual(TEXT("Yaw conversion unchanged"), Frame.Yaw, 20.f);
    TestEqual(TEXT("Mouth open at feature 12"), Frame.JawOpen, 0.7f);
    TestEqual(TEXT("Smile from corners"), Frame.Smile, 0.6f);
    TestEqual(TEXT("Left eye closes independently"), Frame.BlinkL, 0.75f);
    TestTrue(TEXT("Right openness inverted"), FMath::IsNearlyEqual(Frame.BlinkR, 0.2f, 1.e-6f));
    TestEqual(TEXT("Legacy left alias"), Frame.BlinkLeft, Frame.BlinkL);
    TestEqual(TEXT("Legacy right alias"), Frame.BlinkRight, Frame.BlinkR);
    auto Second = MakeFacePacket();
    WriteValue(Second, 1729 + 12 * 4, 0.1f);
    Packet.Append(Second);
    TestTrue(TEXT("Multiple faces accepted"), FOpenSeeFacePacketParser::ParseFirstFace(Packet, Frame));
    TestEqual(TEXT("First face selected"), Frame.JawOpen, 0.7f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVTuberInvalidPacketTest, "VTuber.OpenSeeFace.InvalidAndLost",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FVTuberInvalidPacketTest::RunTest(const FString& Parameters)
{
    FVTuberFaceFrame Frame;
    auto Packet = MakeFacePacket();
    Packet.Pop();
    TestFalse(TEXT("Truncated packet rejected"), FOpenSeeFacePacketParser::ParseFirstFace(Packet, Frame));
    Packet = MakeFacePacket();
    WriteValue(Packet, 1729 + 12 * 4, std::numeric_limits<float>::quiet_NaN());
    TestFalse(TEXT("NaN expression rejected"), FOpenSeeFacePacketParser::ParseFirstFace(Packet, Frame));
    TestFalse(TEXT("No stale face after rejection"), Frame.bHasFace);
    Packet = MakeFacePacket();
    WriteValue(Packet, 53, std::numeric_limits<float>::infinity());
    TestFalse(TEXT("Infinite angle rejected"), FOpenSeeFacePacketParser::ParseFirstFace(Packet, Frame));
    Packet = MakeFacePacket();
    WriteValue(Packet, 1729 + 12 * 4, 3.f);
    WriteValue(Packet, 24, -2.f);
    TestTrue(TEXT("Finite out of range values accepted"), FOpenSeeFacePacketParser::ParseFirstFace(Packet, Frame));
    TestEqual(TEXT("Mouth clamped"), Frame.JawOpen, 1.f);
    TestEqual(TEXT("Blink clamped"), Frame.BlinkL, 1.f);
    Packet[28] = 0;
    TestTrue(TEXT("Tracking loss is a valid packet"), FOpenSeeFacePacketParser::ParseFirstFace(Packet, Frame));
    TestFalse(TEXT("No face on failed 3D fit"), Frame.bHasFace);
    TestEqual(TEXT("Lost expressions clear"), Frame.JawOpen, 0.f);
    return true;
}
#endif
