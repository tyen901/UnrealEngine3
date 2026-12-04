#pragma once

#include "Core.h"

namespace UE3::DebugGeometry
{
template <typename TEmitLine>
void EmitSphereEdges(FVector Center, FLOAT Radius, INT Segments, TEmitLine EmitLine)
{
	Segments = Max(Segments, 4);
	const INT AngleStep = 65536 / Segments;
	INT Latitude = AngleStep;
	FLOAT SinY = 0.0f;
	FLOAT CosY = 1.0f;
	for (INT Y = 0; Y < Segments; ++Y)
	{
		const FLOAT NextSinY = GMath.SinTab(Latitude);
		const FLOAT NextCosY = GMath.CosTab(Latitude);
		FVector PreviousVertex = FVector(SinY, 0.0f, CosY) * Radius + Center;
		FVector NextLatitudeVertex = FVector(NextSinY, 0.0f, NextCosY) * Radius + Center;
		INT Longitude = AngleStep;
		for (INT X = 0; X < Segments; ++X)
		{
			const FLOAT SinX = GMath.SinTab(Longitude);
			const FLOAT CosX = GMath.CosTab(Longitude);
			const FVector Vertex = FVector(CosX * SinY, SinX * SinY, CosY) * Radius + Center;
			EmitLine(PreviousVertex, Vertex);
			EmitLine(PreviousVertex, NextLatitudeVertex);
			PreviousVertex = Vertex;
			NextLatitudeVertex = FVector(CosX * NextSinY, SinX * NextSinY, NextCosY) * Radius + Center;
			Longitude += AngleStep;
		}
		SinY = NextSinY;
		CosY = NextCosY;
		Latitude += AngleStep;
	}
}
}
