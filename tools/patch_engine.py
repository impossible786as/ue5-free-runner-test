#!/usr/bin/env python3
"""Build-time engine patch (applied inside the runner, never committed source).

UE 5.8.4 SetupMobileBasePassUniformParameters only creates the dummy
QuadOverdraw / RWOcclusionBuffer UAVs when
    BasePass <= EMobileBasePass::Opaque || GMaxRHIFeatureLevel > ES3_1
For the Translucent pass on ES3.1 (Vulkan ES3_1 and GLES alike) both UAVs
stay null in FMobileBasePassUniformParameters, but RHI uniform-buffer
binding still enumerates them: Development asserts
"Null Unordered Access View ... FMobileBasePassUniformParameters" and
Shipping SIGSEGVs in RHIThread on the first frame.
Fix: always create the dummy UAVs (the code's own comment says the UAV
"needs to be initialized even if not used").
"""
import os
import sys

UE = os.environ.get("UE", "/home/ue4/UnrealEngine")
PATH = os.path.join(
    UE, "Engine/Source/Runtime/Renderer/Private/MobileBasePassRendering.cpp"
)
OLD = "if (BasePass <= EMobileBasePass::Opaque || GMaxRHIFeatureLevel > ERHIFeatureLevel::ES3_1)"
NEW = "if (true) // GameTest patch: always init dummy UAVs; null UAV crashes ES3.1 translucent pass"

with open(PATH, "r", encoding="utf-8", errors="strict") as f:
    src = f.read()

if NEW in src:
    print("ENGINE_PATCH_ALREADY_APPLIED")
    sys.exit(0)

count = src.count(OLD)
if count != 1:
    print(f"ENGINE_PATCH_FAILED: expected 1 match, found {count} in {PATH}")
    sys.exit(1)

with open(PATH, "w", encoding="utf-8") as f:
    f.write(src.replace(OLD, NEW))
print("ENGINE_PATCH_APPLIED: MobileBasePassRendering.cpp dummy UAVs always created")
