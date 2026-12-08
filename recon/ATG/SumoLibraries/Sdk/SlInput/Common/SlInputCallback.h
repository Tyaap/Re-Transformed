#pragma once
// The input callback interface. SlInput::Update calls OnCallback with 5 as its argument.
// Guessed: the names.
class SlInputCallback
{
public:
	virtual ~SlInputCallback() {}                   // slot 0 (guessed)
	virtual void OnCallback(int reason) = 0;        // SlInput::Update passes 5
};
