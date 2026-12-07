#include <windows.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <list>
#include <map>
#include <new>
#include <math.h>
#include <sensorsapi.h>
#include <sensors.h>
#include <portabledeviceapi.h>
#include <initguid.h>
#include "SlSensorKeys.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SlStringT.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SlTiltSensorClasses.h"
#include "SlInput/Common/SlTiltSensor_Platform.h"
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlInputDevices.h"
#include "SlCore/Common/SlDebug.h"
#include "SlCore/Common/SlString.h"

struct IPortableDeviceValues;
struct ISensor;
struct ISensorDataReport;

// the sensor map's order: the ids' bytes (an inlined memcmp)
bool operator<(const GUID& a, const GUID& b)
{
	return memcmp(&a, &b, sizeof(GUID)) < 0;
}

namespace
{
	const ULONG kReportInterval = 30;

	typedef SlTiltSensor_Platform::SensorMap SensorMap;
	typedef SlTiltSensor_Platform::SensorTypeList SensorTypeList;
}

ULONG __stdcall SlTiltSensor_Platform::AddRef()
{
	return ++m_refCount;
}

ULONG __stdcall SlTiltSensor_Platform::Release()
{
	const ULONG count = --m_refCount;
	if (count == 0)
	{
		delete this;
	}
	return count;
}

// --- SlTiltSensor_Platform ---

HRESULT __stdcall SlTiltSensor_Platform::QueryInterface(REFIID iid, void** object)
{
	*object = 0;
	if (iid == __uuidof(ISensorManagerEvents) || iid == IID_IUnknown)
	{
		*object = this;
		AddRef();
		return S_OK;
	}
	return E_NOINTERFACE;
}

// the report interval asked of a sensor (30 ms)
long SlTiltSensor_Platform::SetReportInterval(ISensor* sensor)
{
	IPortableDeviceValues* values = 0;
	IPortableDeviceValues* results = 0;
	HRESULT hr = CoCreateInstance(__uuidof(PortableDeviceValues), 0, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&values));
	if (SUCCEEDED(hr))
	{
		hr = values->SetUnsignedIntegerValue(SENSOR_PROPERTY_CURRENT_REPORT_INTERVAL, kReportInterval);
		if (SUCCEEDED(hr))
		{
			hr = sensor->SetProperties(values, &results);
		}
	}
	if (hr == S_FALSE)
	{
		HRESULT error = S_OK;
		hr = results->GetErrorValue(SENSOR_PROPERTY_CURRENT_REPORT_INTERVAL, &error);
		if (SUCCEEDED(hr))
		{
			SlDebugPrintfNoLevel("\nSetting current report interval failed with error 0x%X\n", error);
			hr = error;
		}
	}
	if (values != 0)
	{
		values->Release();
	}
	if (results != 0)
	{
		results->Release();
	}
	return hr;
}

// the sensors of a kind (0: all of them)
int SlTiltSensor_Platform::GetSensorCount(int kind)
{
	const SensorMap& sensors = m_sensors;
	if (kind == SlTiltSensorKind_Any)
	{
		return static_cast<int>(sensors.size());
	}
	int count = 0;
	if (!sensors.empty())
	{
		for (SensorMap::const_iterator it = sensors.begin(); it != sensors.end(); ++it)
		{
			if (it->second.m_kind == kind)
			{
				++count;
			}
		}
	}
	return count;
}

// the id of the index'th sensor of a kind (0: of any kind), GUID_NULL when there is none
GUID SlTiltSensor_Platform::GetSensorId(int index, int kind)
{
	GUID id = GUID_NULL;
	bool found = false;
	const SensorMap& sensors = m_sensors;
	if (!sensors.empty())
	{
		for (SensorMap::const_iterator it = sensors.begin(); it != sensors.end() && !found; ++it)
		{
			if (it->second.m_kind == kind || kind == SlTiltSensorKind_Any)
			{
				if (index == 0)
				{
					id = it->first;
					found = true;
				}
				--index;
			}
		}
	}
	return id;
}

// a sensor's state (GUID_NULL: the first sensor), else the tilt sensor's own
int SlTiltSensor_Platform::GetSensorState(GUID id)
{
	if (!m_sensors.empty())
	{
		const SensorMap::iterator it = id == GUID_NULL ? m_sensors.begin() : m_sensors.find(id);
		if (it != m_sensors.end())
		{
			return it->second.m_state;
		}
	}
	return m_state;
}

// a type of sensor to use
void SlTiltSensor_Platform::AddSensorType(GUID type)
{
	m_types.push_back(new GUID(type));
}

// the sensor's latest report through its reader (the reader's default when there is none)
long SlTiltSensor_Platform::GetData(const GUID& id, void* out)
{
	HRESULT hr = E_FAIL;
	ISensorDataReport* report = 0;
	const SensorMap::iterator it = m_sensors.find(id);
	if (it != m_sensors.end())
	{
		if (it->second.m_sensor != 0)
		{
			hr = it->second.m_sensor->GetData(&report);
		}
		if (FAILED(hr))
		{
			SlDebugPrintfNoLevel(" FAILED to get data\n");
			it->second.m_pReader->SetDefault(out);
			return hr;
		}
		it->second.m_pReader->Read(it->second.m_sensor, report, out);
		report->Release();
		return hr;
	}
	return HRESULT_FROM_WIN32(ERROR_NOT_FOUND);
}

SlTiltSensor_Platform::~SlTiltSensor_Platform()
{
	for (SensorTypeList::iterator it = m_types.begin(); it != m_types.end();)
	{
		if (*it != 0)
		{
			delete* it;
		}
		it = m_types.erase(it);
	}
	for (SensorMap::iterator it = m_sensors.begin(); it != m_sensors.end();)
	{
		delete[] it->second.m_name;
		m_sensors.erase(it++);
	}
	m_sensors.clear();
	if (m_pEvents != 0)
	{
		delete m_pEvents;
	}
}

SlTiltSensor_Platform::SlTiltSensor_Platform()
{
	CoInitializeEx(0, COINIT_APARTMENTTHREADED);
	m_pEvents = new SlTiltSensorEvents(this);
	m_state = SlTiltSensorState_Initial;
	m_types.clear();
	m_sensors.clear();
}

// a wide string property kept as the sensor's name (only the friendly name is wanted; the
// name is passed to sprintf as the format)
long SlTiltSensor_Platform::StoreSensorProperty(GUID id, ISensor* sensor, const PROPERTYKEY& key)
{
	PROPVARIANT value;
	PropVariantInit(&value);
	const HRESULT hr = sensor->GetProperty(key, &value);
	if (SUCCEEDED(hr))
	{
		if (value.vt == VT_UI4)
		{
		}
		else if (value.vt == VT_LPWSTR && IsEqualPropertyKey(key, SENSOR_PROPERTY_FRIENDLY_NAME))
		{
			const SlStringT<wchar_t> wide(value.pwszVal);
			SlStringT<char> name;
			SlString16toSlString(wide, name);
			SensorMap& sensors = m_sensors;
			sensors[id].m_name = new char[0x400];
			sprintf(sensors[id].m_name, name.AsChar(), "%s");
		}
	}
	PropVariantClear(&value);
	return hr;
}

// a sensor's state (GUID_NULL: the tilt sensor's own)
void SlTiltSensor_Platform::SetSensorState(GUID id, int state)
{
	if (id == GUID_NULL)
	{
		m_state = state;
		return;
	}
	m_sensors[id].m_state = state;
}

// a sensor gone: marked removed and released
long SlTiltSensor_Platform::RemoveSensor(const GUID& id)
{
	SensorMap& sensors = m_sensors;
	if (!sensors.empty())
	{
		const SensorMap::iterator it = sensors.find(id);
		if (it != sensors.end())
		{
			SetSensorState(id, SlTiltSensorState_Removed);
			if (it->second.m_sensor != 0)
			{
				it->second.m_sensor->Release();
				it->second.m_sensor = 0;
				SlDebugPrintfNoLevel(" Removed Sensor\n");
			}
		}
	}
	return S_OK;
}

// the sensor manager's sensors: the wanted types are given as typeCount GUIDs after it; those
// sensors get a permission request and are added
long SlTiltSensor_Platform::Init(SlTiltSensor_Platform* sensor, int typeCount, ...)
{
	va_list types;
	va_start(types, typeCount);
	for (; typeCount > 0; --typeCount)
	{
		sensor->AddSensorType(va_arg(types, GUID));
	}
	va_end(types);
	if (CoCreateInstance(CLSID_SensorManager, 0, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&sensor->m_pManager)) < 0)
	{
		SlDebugPrintfNoLevel("Unable to CoCreateInstance() the SensorManager.");
		return E_FAIL;
	}
	HRESULT hr = sensor->m_pManager->SetEventSink(sensor);
	if (FAILED(hr))
	{
		return hr;
	}
	ISensorCollection* sensors = 0;
	hr = sensor->m_pManager->GetSensorsByCategory(SENSOR_CATEGORY_ALL, &sensors);
	if (FAILED(hr))
	{
		SlDebugPrintfNoLevel("Unable to find any sensors on the computer.");
		return E_FAIL;
	}
	if (sensors != 0)
	{
		ULONG count = 0;
		hr = sensors->GetCount(&count);
		if (SUCCEEDED(hr))
		{
			ISensorCollection* request = 0;
			if (FAILED(CoCreateInstance(CLSID_SensorCollection, 0, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&request))))
			{
				SlDebugPrintfNoLevel("Unable to CoCreateInstance() a SensorCollection.");
				return E_FAIL;
			}
			for (ULONG i = 0; i < count; ++i)
			{
				ISensor* found;
				sensors->GetAt(i, &found);
				SENSOR_TYPE_ID type = GUID_NULL;
				found->GetType(&type);
				SensorTypeList::iterator it = sensor->m_types.begin();
				while (it != sensor->m_types.end() && !(**it == type))
				{
					++it;
				}
				if (it != sensor->m_types.end())
				{
					request->Clear();
					request->Add(found);
					if (FAILED(sensor->m_pManager->RequestPermissions(0, request, TRUE)))
					{
						sensor->SetSensorState(GUID_NULL, 0);
						SlDebugPrintfNoLevel("No permission to access Requested Sensor.");
					}
				}
				found->Release();
			}
			request->Release();
			for (ULONG i = 0; i < count; ++i)
			{
				ISensor* found;
				if (SUCCEEDED(sensors->GetAt(i, &found)))
				{
					SensorState state = SENSOR_STATE_ERROR;
					found->GetState(&state);
					sensor->OnSensorEnter(found, state);
					found->Release();
				}
			}
		}
	}
	sensors->Release();
	return hr;
}

// a sensor of a wanted type, usable and with permission: its name, kind and reader kept, its
// events and a 30 ms report interval asked for, and marked ready
long SlTiltSensor_Platform::AddSensor(ISensor* sensor)
{
	SENSOR_ID id = GUID_NULL;
	if (sensor == 0)
	{
		return E_POINTER;
	}
	SensorState state;
	sensor->GetState(&state);
	SENSOR_TYPE_ID type = GUID_NULL;
	HRESULT hr = sensor->GetType(&type);
	if (FAILED(hr))
	{
		return hr;
	}
	hr = sensor->GetID(&id);
	if (SUCCEEDED(hr))
	{
		SensorTypeList::iterator it = m_types.begin();
		while (it != m_types.end() && !(**it == type))
		{
			++it;
		}
		if (it == m_types.end() || state == SENSOR_STATE_ACCESS_DENIED)
		{
			return E_FAIL;
		}
		if (type == SENSOR_TYPE_ACCELEROMETER_3D)
		{
			if (SlTiltSensor_SupportsAccelerometer(sensor) != S_OK)
			{
				return E_FAIL;
			}
		}
		else if (type == SENSOR_TYPE_AGGREGATED_DEVICE_ORIENTATION)
		{
			if (SlTiltSensor_SupportsOrientation(sensor) != S_OK)
			{
				return E_FAIL;
			}
		}
		if (m_sensors.empty() || m_sensors.find(id) == m_sensors.end())
		{
			StoreSensorProperty(id, sensor, SENSOR_PROPERTY_FRIENDLY_NAME);
			SlSensorDataReader* reader;
			if (type == SENSOR_TYPE_ACCELEROMETER_3D)
			{
				m_sensors[id].m_kind = SlTiltSensorKind_Accelerometer;
				reader = &m_accelerometerReader;
				m_sensors[id].m_pReader = reader;
			}
			else if (type == SENSOR_TYPE_AGGREGATED_DEVICE_ORIENTATION)
			{
				m_sensors[id].m_kind = SlTiltSensorKind_Orientation;
				reader = &m_orientationReader;
				m_sensors[id].m_pReader = reader;
			}
		}
		sensor->SetEventSink(m_pEvents);
		GUID events[1] = { SENSOR_EVENT_DATA_UPDATED };
		hr = sensor->SetEventInterest(events, 1);
		sensor->AddRef();
		m_sensors[id].m_sensor = sensor;
	}
	SetReportInterval(sensor);
	SetSensorState(id, SlTiltSensorState_Ready);
	return hr;
}

// ISensorManagerEvents::OnSensorEnter: a sensor plugged in
HRESULT __stdcall SlTiltSensor_Platform::OnSensorEnter(ISensor* sensor, SensorState)
{
	if (sensor == 0)
	{
		return E_POINTER;
	}
	SENSOR_TYPE_ID type = GUID_NULL;
	const HRESULT hr = sensor->GetType(&type);
	if (FAILED(hr))
	{
		return hr;
	}
	return AddSensor(sensor);
}

// the sensor map and list of wanted types
template class std::map<GUID, SlTiltSensorInfo>;
template class std::list<GUID*>;
