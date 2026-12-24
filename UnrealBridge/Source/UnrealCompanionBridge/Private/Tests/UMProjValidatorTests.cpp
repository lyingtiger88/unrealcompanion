#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "UMProjValidator.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FUMProjValidatorRejectsInvalidManifestTest,
    "UnrealCompanion.UMProj.Validator.RejectsInvalidManifest",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FUMProjValidatorRejectsInvalidManifestTest::RunTest(const FString& Parameters)
{
    FUMProjManifest Manifest;
    Manifest.Format = TEXT("not-unreal-companion");
    Manifest.FormatVersion = TEXT("99.0.0");
    Manifest.PackageId = TEXT("not-a-guid");
    Manifest.Source.EngineVersion = TEXT("5.8.0");

    const FUMProjValidationReport Report =
        FUMProjValidator::ValidateManifest(Manifest, TEXT("5.8.0"));

    TestFalse(TEXT("Invalid manifest must not pass validation"), Report.bIsValid);
    TestTrue(TEXT("Validation must return at least one error"), Report.Issues.Num() > 0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FUMProjValidatorRejectsUnsafePayloadPathTest,
    "UnrealCompanion.UMProj.Validator.RejectsUnsafePayloadPath",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FUMProjValidatorRejectsUnsafePayloadPathTest::RunTest(const FString& Parameters)
{
    FUMProjManifest Manifest;
    Manifest.Format = TEXT("unreal-companion");
    Manifest.FormatVersion = TEXT("0.1.0");
    Manifest.PackageId = TEXT("8c3d5a91-8f31-4c12-8d65-2e12d5c9e701");
    Manifest.Source.EngineVersion = TEXT("5.8.0");

    FUMProjOperationDescriptor Operation;
    Operation.Id = TEXT("a4c72e10-3d91-4a58-9b26-0f7d8c2e5a11");
    Operation.Kind = TEXT("actor.transform.set");
    Operation.TargetId = TEXT("1f6b8c20-5a43-4d91-8e72-3c9b0a5d6f14");
    Operation.PayloadPath = TEXT("../../outside.json");
    Operation.ExpectedStateHash = TEXT("0123456789abcdef");
    Manifest.Operations.Add(Operation);

    const FUMProjValidationReport Report =
        FUMProjValidator::ValidateManifest(Manifest, TEXT("5.8.0"));

    TestFalse(TEXT("Path traversal must fail validation"), Report.bIsValid);
    return true;
}

#endif
