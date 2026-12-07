#pragma once
// Hand-written. Which audio nodes GameAudioManager::AutoCreateAudioNodes builds
// (ShouldCreateNode / SetupAutoAudioNode): 0 weapon pods, 1 trigger phantoms
// sending the transform-gate messages, 2 entities in the audio folder (the "Play_Asteroid" event).
// Known: the values and what each picks. Assumed: the names (from the definitions they create).
enum AutoGenType
{
	AutoGenType_WeaponPod = 0,
	AutoGenType_TransformGate = 1,
	AutoGenType_Asteroid = 2,
};
