#pragma once
// Hand-written: the input callback interface (the original's SlInputCallback; SlInput::SetCallbackHandler
// sets SlInput::ms_pCallbackHandler). The handler is never set, so only the call SlInput::Update makes is
// known, with 5 as its argument.
// Known: the slot and its argument. Guessed: the names.
class SlInputCallback
{
public:
	virtual ~SlInputCallback() {}                   // slot 0 (guessed)
	virtual void OnCallback(int reason) = 0;        // SlInput::Update passes 5
};
