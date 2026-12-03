/*=============================================================================
	XnaForceFeedbackManager.cpp: UXnaForceFeedbackManager code. This is the
	platform specific implementation of the UForceFeedbackManager interface.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "WinDrvPrivate.h"

IMPLEMENT_CLASS(UXnaForceFeedbackManager);

/**
 * Applies the current waveform data to the gamepad/mouse/etc
 *
 * @param DeviceID The device that needs updating
 * @param DeltaTime The amount of elapsed time since the last update
 */
void UXnaForceFeedbackManager::ApplyForceFeedback(INT DeviceID, FLOAT DeltaTime)
{
	XINPUT_VIBRATION Feedback;
	GetRumbleState(DeltaTime, Feedback.wLeftMotorSpeed, Feedback.wRightMotorSpeed);
	XInputSetState(DeviceID, &Feedback);
}

void UXnaForceFeedbackManager::GetRumbleState(FLOAT DeltaTime, WORD& LeftAmount, WORD& RightAmount)
{
	LeftAmount = RightAmount = 0;
	if (!FFWaveform || bIsPaused)
	{
		return;
	}

	UpdateWaveformData(DeltaTime);
	if (FFWaveform)
	{
		const FWaveformSample& Sample = FFWaveform->Samples(CurrentSample);
		LeftAmount = EvaluateFunction(Sample.LeftFunction, Sample.LeftAmplitude, DeltaTime, Sample.Duration);
		RightAmount = EvaluateFunction(Sample.RightFunction, Sample.RightAmplitude, DeltaTime, Sample.Duration);
		if (ScaleAllWaveformsBy != 1.f)
		{
			LeftAmount = WORD(INT(LeftAmount * ScaleAllWaveformsBy));
			RightAmount = WORD(INT(RightAmount * ScaleAllWaveformsBy));
		}
	}
}

WORD UXnaForceFeedbackManager::EvaluateFunction(BYTE Function, BYTE Amplitude, FLOAT DeltaTime, FLOAT Duration)
{
	constexpr INT MotorUnitsPerPercent = MAXWORD / 100;
	switch (Function)
	{
		case WF_Constant:
			return WORD(Amplitude * MotorUnitsPerPercent);
		case WF_LinearIncreasing:
			return WORD(INT((ElapsedTime / Duration) * Amplitude * MotorUnitsPerPercent));
		case WF_LinearDecreasing:
			return WORD(INT((1.f - ElapsedTime / Duration) * Amplitude * MotorUnitsPerPercent));
		case WF_Sin0to90:
			return WORD(INT(sinl((static_cast<long double>(DeltaTime) / Duration) * (PI / 2.0))
				* Amplitude * MotorUnitsPerPercent));
		case WF_Sin90to180:
			return WORD(INT(sinl((1.0L + static_cast<long double>(DeltaTime) / Duration) * (PI / 2.0))
				* Amplitude * MotorUnitsPerPercent));
		case WF_Sin0to180:
			return WORD(INT(sinl((static_cast<long double>(DeltaTime) / Duration) * PI)
				* Amplitude * MotorUnitsPerPercent));
		case WF_Noise:
			return WORD(INT(FLOAT(rand()) * (Amplitude * MotorUnitsPerPercent) * (1.f / RAND_MAX)));
		default:
			return 0;
	}
}

/** Clear any vibration going on this device right away. */
void UXnaForceFeedbackManager::ForceClearWaveformData(INT DeviceID)
{
	XINPUT_VIBRATION Feedback;
	Feedback.wLeftMotorSpeed = 0;
	Feedback.wRightMotorSpeed = 0;
	// Update the motor with the data
	XInputSetState(DeviceID,&Feedback);
}

