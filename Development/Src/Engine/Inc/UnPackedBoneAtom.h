#ifndef _INC_UNPACKEDBONEATOM
#define _INC_UNPACKEDBONEATOM

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
// The reflected BoneAtom in a node is packed, unlike the SIMD working value.
struct FAnimNodeBoneAtom
{
    FLOAT Rotation[4];
    FVector Translation;
    FLOAT Scale;

    FAnimNodeBoneAtom& operator=(const FBoneAtom& Atom)
    {
        const FQuat Quat = Atom.GetRotation();
        Rotation[0] = Quat.X;
        Rotation[1] = Quat.Y;
        Rotation[2] = Quat.Z;
        Rotation[3] = Quat.W;
        Translation = Atom.GetTranslation();
        Scale = Atom.GetScale();
        return *this;
    }

    FVector GetTranslation() const { return Translation; }
    void SetTranslation(const FVector& Value) { Translation = Value; }
    void AddToTranslation(const FVector& Value) { Translation += Value; }

    FQuat GetRotation() const { return FQuat(Rotation[0],Rotation[1],Rotation[2],Rotation[3]); }
    void SetRotation(const FQuat& Value)
    {
        Rotation[0] = Value.X;
        Rotation[1] = Value.Y;
        Rotation[2] = Value.Z;
        Rotation[3] = Value.W;
    }

    void NormalizeRotation()
    {
        FQuat Value = GetRotation();
        Value.Normalize();
        SetRotation(Value);
    }

    operator FBoneAtom() const
    {
        return FBoneAtom(GetRotation(),Translation,Scale);
    }
};
#endif

#endif
