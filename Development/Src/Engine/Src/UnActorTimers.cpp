/*=============================================================================
	UnActorTimers.cpp: Script timers owned by actors.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
static_assert(offsetof(AActor, Timers) == 0x78);
static_assert(sizeof(FTimerData) == 0x18);
static_assert(offsetof(FTimerData, FuncName) == 0x04);
static_assert(offsetof(FTimerData, Rate) == 0x0c);
static_assert(offsetof(FTimerData, Count) == 0x10);
static_assert(offsetof(FTimerData, TimerObj) == 0x14);
#endif

void AActor::SetTimer( FLOAT Rate,UBOOL bLoop,FName FuncName, UObject* inObj )
{
	if (bStatic)
	{
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
		debugf(NAME_Error, TEXT("SetTimer() called on bStatic Actor %s"), *GetName());
#endif
	}
	else
	{
		if( !inObj ) { inObj = this; }

		UBOOL bFoundEntry = 0;
		for (INT Idx = 0; Idx < Timers.Num() && !bFoundEntry; Idx++)
		{
			if( Timers(Idx).FuncName == FuncName &&
				Timers(Idx).TimerObj == inObj )
			{
				bFoundEntry = 1;
				if (Rate == 0.f)
				{
					// timer will be cleared in UpdateTimers
					Timers(Idx).Rate = 0.f;
				}
				else
				{
					Timers(Idx).bLoop = bLoop;
					Timers(Idx).Rate = Rate;
					Timers(Idx).Count = 0.f;
				}
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
				Timers(Idx).bPaused = FALSE;
#endif
			}
		}
		if (!bFoundEntry)
		{
#if defined(_DEBUG) && !defined(UE3_RETAIL_NATIVE_LOOKUP)
			inObj->FindFunctionChecked(FuncName);
#endif
			const INT Idx = Timers.AddZeroed();
			Timers(Idx).TimerObj = inObj;
			Timers(Idx).FuncName = FuncName;
			Timers(Idx).bLoop = bLoop;
			Timers(Idx).Rate = Rate;
			Timers(Idx).Count = 0.f;
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
			Timers(Idx).bPaused = FALSE;
			Timers(Idx).TimerTimeDilation = 1.0f;
#endif
		}
	}
}

void AActor::ClearTimer( FName FuncName, UObject* inObj )
{
	if( !inObj ) { inObj = this; }

	for (INT Idx = 0; Idx < Timers.Num(); Idx++)
	{
		if( Timers(Idx).FuncName == FuncName &&
			Timers(Idx).TimerObj == inObj )
		{
			// set the rate to 0.f and let UpdateTimers clear it
			Timers(Idx).Rate = 0.f;
		}
	}
}

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
void AActor::ClearAllTimers( UObject* inObj )
{
	if( !inObj ) { inObj = this; }

	for (INT Idx = 0; Idx < Timers.Num(); Idx++)
	{
		if( Timers(Idx).TimerObj == inObj )
		{
			// set the rate to 0.f and let UpdateTimers clear it
			Timers(Idx).Rate = 0.f;
		}
	}
}

void AActor::PauseTimer( UBOOL bPause, FName inTimerFunc, UObject* inObj )
{
	if( !inObj ) { inObj = this; }

	for( INT Idx = 0; Idx < Timers.Num(); Idx++ )
	{
		if( Timers(Idx).FuncName == inTimerFunc &&
			Timers(Idx).TimerObj == inObj )
		{
			Timers(Idx).bPaused = bPause;
		}
	}
}

#endif

UBOOL AActor::IsTimerActive( FName FuncName, UObject* inObj )
{
	if( !inObj ) { inObj = this; }

	UBOOL Return = FALSE;
	for (INT Idx = 0; Idx < Timers.Num(); Idx++)
	{
		if( Timers(Idx).FuncName == FuncName &&
			Timers(Idx).TimerObj == inObj )
		{
			Return = (Timers(Idx).Rate > 0.f);
			break;
		}
	}
	return Return;
}

FLOAT AActor::GetTimerCount( FName FuncName, UObject* inObj )
{
	if( !inObj ) { inObj = this; }

	FLOAT Result = -1.f;
	for (INT Idx = 0; Idx < Timers.Num(); Idx++)
	{
		if( Timers(Idx).FuncName == FuncName &&
			Timers(Idx).TimerObj == inObj )
		{
			Result = Timers(Idx).Count;
			break;
		}
	}
	return Result;
}

FLOAT AActor::GetTimerRate( FName FuncName, UObject* inObj )
{
	if( !inObj ) { inObj = this; }

	for (INT Idx = 0; Idx < Timers.Num(); Idx++)
	{
		if( Timers(Idx).FuncName == FuncName &&
			Timers(Idx).TimerObj == inObj )
		{
			return Timers(Idx).Rate;
		}
	}

	return -1.f;
}


#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
void AActor::ModifyTimerTimeDilation( const FName TimerName, const FLOAT InTimerTimeDilation, UObject* inObj )
{
	if( !inObj ) { inObj = this; }

	for( INT Idx = 0; Idx < Timers.Num(); Idx++ )
	{
		if( ( Timers(Idx).FuncName == TimerName ) && ( Timers(Idx).TimerObj == inObj ) )
		{
			Timers(Idx).TimerTimeDilation = InTimerTimeDilation;
			break;
		}
	}
}


void AActor::ResetTimerTimeDilation( const FName TimerName, UObject* inObj )
{
	if( !inObj ) { inObj = this; }

	for( INT Idx = 0; Idx < Timers.Num(); Idx++ )
	{
		if( ( Timers(Idx).FuncName == TimerName ) && ( Timers(Idx).TimerObj == inObj ) )
		{
			Timers(Idx).TimerTimeDilation = 1.0f;
			break;
		}
	}
}
#endif

void AActor::UpdateTimers(FLOAT DeltaSeconds)
{
	// Advance existing timers before callbacks can create or reset entries.
	for (INT Idx = 0; Idx < Timers.Num(); Idx++)
	{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
		Timers(Idx).Count += DeltaSeconds;
#else
		if( !Timers(Idx).bPaused )
		{
			Timers(Idx).Count += (DeltaSeconds * Timers(Idx).TimerTimeDilation);
		}
#endif
	}

	UBOOL bRemoveTimer = FALSE;

	for (INT Idx = 0; Idx < Timers.Num() && !IsPendingKill(); Idx++)
	{
		// A preceding callback can clear this timer in the same tick.
		if (Timers(Idx).Rate == 0.f
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
			|| Timers(Idx).TimerObj == NULL || Timers(Idx).TimerObj->IsPendingKill()
#endif
		)
		{
			Timers.Remove(Idx--, 1);
		}
		else if (Timers(Idx).Rate < Timers(Idx).Count)
		{
			UObject* TimerObj = Timers(Idx).TimerObj;

			bRemoveTimer = FALSE;

			INT CallCount = Timers(Idx).bLoop == 1 ? appTrunc(Timers(Idx).Count/Timers(Idx).Rate) : 1;

			UFunction *Func = TimerObj->FindFunction(Timers(Idx).FuncName);
			if( Func == NULL ||
				!Timers(Idx).bLoop )
			{
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
				if( Func == NULL )
				{
					debugf(NAME_Warning,
						TEXT("Failed to find function %s for timer in actor %s"),
						*Timers(Idx).FuncName.ToString(), *TimerObj->GetName() );
				}
#endif
				bRemoveTimer = TRUE;
			}
			else
			{
				Timers(Idx).Count -= CallCount * Timers(Idx).Rate;
			}

			if( Func != NULL )
			{
				void *FuncParms = appAlloca(Func->ParmsSize);
				while( CallCount > 0 )
				{
					if (Func->ParmsSize)
					{
						appMemzero(FuncParms, Func->ParmsSize);
					}
					TimerObj->ProcessEvent(Func,FuncParms);
					CallCount--;

					if( !IsPendingKill() )
					{
						if( Timers(Idx).Rate == 0 )
						{
							bRemoveTimer = TRUE;
							break;
						}
						else if( Timers(Idx).Count == 0.f )
						{
							// Keep a timer that reset itself during the callback.
							bRemoveTimer = FALSE;
						}
					}
				}
			}

			if( bRemoveTimer &&
				!IsPendingKill() )
			{
				Timers.Remove(Idx--,1);
			}
		}
	}

}
