/*=============================================================================
    BrushBuilder.h: Retail Editor.BrushBuilder native class.
=============================================================================*/

#pragma once

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

extern FName EDITOR_Build;

namespace UE3::RetailEditor
{

#pragma pack(push, 4)
struct FBuilderPoly
{
	TArray<INT> VertexIndices;
	INT Direction = 0;
	FName ItemName = NAME_None;
	INT PolyFlags = 0;
};
struct BrushBuilder_eventBuild_Parms
{
	UBOOL ReturnValue;
	explicit BrushBuilder_eventBuild_Parms(EEventParm) : ReturnValue(FALSE) {}
};
class UBrushBuilder : public UObject
{
public:
    //## BEGIN PROPS BrushBuilder
    FStringNoInit BitmapFilename;
    FStringNoInit ToolTip;
    TArrayNoInit<FVector> Vertices;
    TArrayNoInit<FBuilderPoly> Polys;
    FName Group;
    BITFIELD MergeCoplanars:1;
    //## END PROPS BrushBuilder

    virtual void BeginBrush(UBOOL InMergeCoplanars,FName InGroup);
    virtual UBOOL EndBrush();
    virtual INT GetVertexCount();
    virtual FVector GetVertex(INT I);
    virtual INT GetPolyCount();
    virtual UBOOL BadParameters(const FString& msg=TEXT(""));
    virtual INT Vertexv(FVector V);
    virtual INT Vertex3f(FLOAT X,FLOAT Y,FLOAT Z);
    virtual void Poly3i(INT Direction,INT I,INT J,INT K,FName ItemName=NAME_None,UBOOL bIsTwoSidedNonSolid=FALSE);
    virtual void Poly4i(INT Direction,INT I,INT J,INT K,INT L,FName ItemName=NAME_None,UBOOL bIsTwoSidedNonSolid=FALSE);
    virtual void PolyBegin(INT Direction,FName ItemName=NAME_None);
    virtual void Polyi(INT I);
    virtual void PolyEnd();
    DECLARE_FUNCTION(execBeginBrush)
    {
        P_GET_UBOOL(InMergeCoplanars);
        P_GET_NAME(InGroup);
        P_FINISH;
        this->BeginBrush(InMergeCoplanars,InGroup);
    }
    DECLARE_FUNCTION(execEndBrush)
    {
        P_FINISH;
        *(UBOOL*)Result=this->EndBrush();
    }
    DECLARE_FUNCTION(execGetVertexCount)
    {
        P_FINISH;
        *(INT*)Result=this->GetVertexCount();
    }
    DECLARE_FUNCTION(execGetVertex)
    {
        P_GET_INT(I);
        P_FINISH;
        *(FVector*)Result=this->GetVertex(I);
    }
    DECLARE_FUNCTION(execGetPolyCount)
    {
        P_FINISH;
        *(INT*)Result=this->GetPolyCount();
    }
    DECLARE_FUNCTION(execBadParameters)
    {
        P_GET_STR_OPTX(msg,TEXT(""));
        P_FINISH;
        *(UBOOL*)Result=this->BadParameters(msg);
    }
    DECLARE_FUNCTION(execVertexv)
    {
        P_GET_STRUCT(FVector,V);
        P_FINISH;
        *(INT*)Result=this->Vertexv(V);
    }
    DECLARE_FUNCTION(execVertex3f)
    {
        P_GET_FLOAT(X);
        P_GET_FLOAT(Y);
        P_GET_FLOAT(Z);
        P_FINISH;
        *(INT*)Result=this->Vertex3f(X,Y,Z);
    }
    DECLARE_FUNCTION(execPoly3i)
    {
        P_GET_INT(Direction);
        P_GET_INT(I);
        P_GET_INT(J);
        P_GET_INT(K);
        P_GET_NAME_OPTX(ItemName,NAME_None);
        P_GET_UBOOL_OPTX(bIsTwoSidedNonSolid,FALSE);
        P_FINISH;
        this->Poly3i(Direction,I,J,K,ItemName,bIsTwoSidedNonSolid);
    }
    DECLARE_FUNCTION(execPoly4i)
    {
        P_GET_INT(Direction);
        P_GET_INT(I);
        P_GET_INT(J);
        P_GET_INT(K);
        P_GET_INT(L);
        P_GET_NAME_OPTX(ItemName,NAME_None);
        P_GET_UBOOL_OPTX(bIsTwoSidedNonSolid,FALSE);
        P_FINISH;
        this->Poly4i(Direction,I,J,K,L,ItemName,bIsTwoSidedNonSolid);
    }
    DECLARE_FUNCTION(execPolyBegin)
    {
        P_GET_INT(Direction);
        P_GET_NAME_OPTX(ItemName,NAME_None);
        P_FINISH;
        this->PolyBegin(Direction,ItemName);
    }
    DECLARE_FUNCTION(execPolyi)
    {
        P_GET_INT(I);
        P_FINISH;
        this->Polyi(I);
    }
    DECLARE_FUNCTION(execPolyEnd)
    {
        P_FINISH;
        this->PolyEnd();
    }
    UBOOL eventBuild()
    {
        BrushBuilder_eventBuild_Parms Parms(EC_EventParm);
        Parms.ReturnValue=FALSE;
        ProcessEvent(FindFunctionChecked(EDITOR_Build),&Parms);
        return Parms.ReturnValue;
    }
    DECLARE_ABSTRACT_CLASS(UBrushBuilder,UObject,0,Editor)
    NO_DEFAULT_CONSTRUCTOR(UBrushBuilder)
    static const TCHAR* StaticConfigName() { return TEXT("Engine"); }
};
#pragma pack(pop)
static_assert(sizeof(FBuilderPoly)==0x1c);
static_assert(sizeof(UBrushBuilder)==0x78);
static_assert(offsetof(UBrushBuilder, Vertices)==0x54);
static_assert(offsetof(UBrushBuilder, Polys)==0x60);
static_assert(offsetof(UBrushBuilder, Group)==0x6c);

}
