#pragma once
// Hand-written. The Windows 7 Sensor API wrapper behind the tilt input (ATG/SumoLibraries/
// SlInput/SlTiltSensor_Platform.cpp): the sensor manager's event sink, the event sink of each
// sensor, and the two readers of the sensors' data reports. The classes' headers include this one.
// The classes: SlTiltSensor_Platform (ISensorManagerEvents, then the virtual destructor),
// SlTiltSensorEvents (ISensorEvents, the destructor; OnStateChanged is the shared "return S_OK"),
// SlSensorDataReader, SlOrientationSensorReader and SlAccelerometerSensorReader (the destructor, then Read and SetDefault, COM-style __stdcall). Guessed: the member names; the reader's first two base methods being pure. No
#include <windows.h>

struct IPortableDeviceValues;
struct ISensor;
struct ISensorDataReport;
// The Sensor API's OLE headers need USER's MSG, which the lean windows.h of WwiseSdk.h leaves out
// (only the all-headers check src/SART.cpp includes both); winuser.h's own definition.
#ifdef NOUSER
typedef struct tagMSG
{
	HWND hwnd;
	UINT message;
	WPARAM wParam;
	LPARAM lParam;
	DWORD time;
	POINT pt;
} MSG, * PMSG, NEAR* NPMSG, FAR* LPMSG;
#endif
#include <list>
#include <map>
#include <sensorsapi.h>
#include <sensors.h>

class SlTiltSensor_Platform;

// the data fields a usable sensor must have (SlTiltSensorClasses.cpp; S_OK when it has them all)
long SlTiltSensor_SupportsOrientation(ISensor* sensor);      // 0x00618FD0
long SlTiltSensor_SupportsAccelerometer(ISensor* sensor);    // 0x00619180

// the sensor map's order: the ids' bytes
bool operator<(const GUID& a, const GUID& b);                               // 0x00614070

// A reader of one kind of data report into the caller's buffer (the report's values, then the
// timestamp).
class SlSensorDataReader
{
public:
	SlSensorDataReader();                                                   // 0x00618F70
	virtual ~SlSensorDataReader();                                          // 0x00618F80
	virtual HRESULT __stdcall Read(ISensor* sensor, ISensorDataReport* report, void* out) = 0;
	virtual HRESULT __stdcall SetDefault(void* out) = 0;
};

// the aggregated device orientation: the rotation matrix
class SlOrientationSensorReader : public SlSensorDataReader
{
public:
	virtual HRESULT __stdcall Read(ISensor* sensor, ISensorDataReport* report, void* out);   // 0x00619050
	virtual HRESULT __stdcall SetDefault(void* out);                                         // 0x00619020
};

// the 3D accelerometer: the acceleration in g
class SlAccelerometerSensorReader : public SlSensorDataReader
{
public:
	virtual HRESULT __stdcall Read(ISensor* sensor, ISensorDataReport* report, void* out);   // 0x00619230
	virtual HRESULT __stdcall SetDefault(void* out);                                         // 0x00619210
};

// Guessed: the names (the old file-local consts). The kind of a sensor; 0 asks for any kind.
enum SlTiltSensorKind
{
    SlTiltSensorKind_Any = 0,
    SlTiltSensorKind_Accelerometer = 1,
    SlTiltSensorKind_Orientation = 2
};

// Guessed: the names (the old file-local consts; Initial: the constructor sets 1). The state of a sensor or of the tilt sensor itself.
enum SlTiltSensorState
{
    SlTiltSensorState_Initial = 1,
    SlTiltSensorState_Ready = 2,
    SlTiltSensorState_Removed = 3
};

// What the tilt sensor knows of one sensor.
struct SlTiltSensorInfo
{
	int m_state;                        // +0x0  SlTiltSensorState
	int m_kind;                         // +0x4  SlTiltSensorKind
	char* m_name;                       // +0x8  new[] 0x400
	ISensor* m_sensor;                  // +0xC
	SlSensorDataReader* m_pReader;      // +0x10 one of the tilt sensor's two readers
};

// The sensors' event sink: only a sensor leaving is handled.
class SlTiltSensorEvents : public ISensorEvents
{
public:
	explicit SlTiltSensorEvents(SlTiltSensor_Platform* owner);              // 0x006194D0
	// IUnknown
	virtual HRESULT __stdcall QueryInterface(REFIID iid, void** object);    // 0x00619470
	virtual ULONG __stdcall AddRef();                                       // 0x006193C0
	virtual ULONG __stdcall Release();                                      // 0x006193D0
	// ISensorEvents
	virtual HRESULT __stdcall OnStateChanged(ISensor*, SensorState) { return S_OK; }
	virtual HRESULT __stdcall OnDataUpdated(ISensor* sensor, ISensorDataReport* report);    // 0x006193F0
	virtual HRESULT __stdcall OnEvent(ISensor* sensor, REFGUID eventId, IPortableDeviceValues* data);   // 0x00619400
	virtual HRESULT __stdcall OnLeave(REFSENSOR_ID id);                     // 0x00619410
	virtual ~SlTiltSensorEvents() {}

	ULONG m_refCount;                   // +0x4
	SlTiltSensor_Platform* m_pOwner;    // +0x8
};

// The sensor manager's event sink: the wanted sensor types, every sensor of them and their readers.
class SlTiltSensor_Platform : public ISensorManagerEvents
{
public:
	typedef std::map<GUID, SlTiltSensorInfo> SensorMap;
	typedef std::list<GUID*> SensorTypeList;

	SlTiltSensor_Platform();                                                // 0x006154E0
	// IUnknown
	virtual HRESULT __stdcall QueryInterface(REFIID iid, void** object);    // 0x00614250
	virtual ULONG __stdcall AddRef();                                       // 0x006140F0
	virtual ULONG __stdcall Release();                                      // 0x00614100
	// ISensorManagerEvents
	virtual HRESULT __stdcall OnSensorEnter(ISensor* sensor, SensorState state);    // 0x00615F80
	virtual ~SlTiltSensor_Platform();                                       // 0x00615200

	long SetReportInterval(ISensor* sensor);                                   // 0x006142B0
	int GetSensorCount(int kind);                                           // 0x00614B70
	GUID GetSensorId(int index, int kind);                                  // 0x00614BE0
	int GetSensorState(GUID id);                                            // 0x00614FA0
	void AddSensorType(GUID type);                                          // 0x00615040
	long GetData(const GUID& id, void* out);                                // 0x006150D0
	long StoreSensorProperty(GUID id, ISensor* sensor, const PROPERTYKEY& key);    // 0x00615700
	void SetSensorState(GUID id, int state);                                // 0x006158C0
	long RemoveSensor(const GUID& id);                                      // 0x00615950
	static long Init(SlTiltSensor_Platform* sensor, int typeCount, ...);    // 0x006159D0
	long AddSensor(ISensor* sensor);                                           // 0x00615CE0

	int m_state;                                    // +0x4  of no sensor in particular
	SensorMap m_sensors;                            // +0x8
	SensorTypeList m_types;                         // +0x18 (the map is 0x10: head +0xC, size +0x10)
	SlOrientationSensorReader m_orientationReader;
	SlAccelerometerSensorReader m_accelerometerReader;
	ULONG m_refCount;
	ISensorManager* m_pManager;
	SlTiltSensorEvents* m_pEvents;
};
