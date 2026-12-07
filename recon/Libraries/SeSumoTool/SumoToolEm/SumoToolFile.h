#pragma once
// Hand-written. A file the Sumo Tool node has loaded: counted by the node (EmSumoToolNode::UnloadFile
// 0x0049D860). Known: the count at +4; the rest is not read by anything reconstructed yet.
class SumoToolFile
{
public:
	char m_unknown0[0x4];
	int m_refCount;                         // +0x04
};
