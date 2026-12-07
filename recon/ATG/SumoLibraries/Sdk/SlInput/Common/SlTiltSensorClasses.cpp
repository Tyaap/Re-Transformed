// The readers of the sensors' data reports (SlSensorDataReader, SlOrientationSensorReader,
// SlAccelerometerSensorReader), the test of the data fields a sensor needs, the sensors' event sink
// (SlTiltSensorEvents) and the tilt reader (SlTiltReader); the file is named after
// SlInput/Common/SlTiltSensorClasses.h.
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
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SlTiltSensorClasses.h"
#include "SlInput/Common/SlTiltSensor_Platform.h"
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlInputDevices.h"

struct IPortableDeviceValues;
struct ISensor;
struct ISensorDataReport;

namespace
{
	// the accelerometer's report and the orientation's
	struct SlAccelerometerReport
	{
		float m_x, m_y, m_z;
		unsigned int _pad0C;
		ULONGLONG m_timestamp;
	};

	struct SlOrientationReport
	{
		float m_matrix[9];
		unsigned int _pad24;
		ULONGLONG m_timestamp;
	};

	union SlSensorReport
	{
		SlAccelerometerReport m_accelerometer;
		SlOrientationReport m_orientation;
	};
}

// --- SlSensorDataReader: a reader of one kind of data report ---

SlSensorDataReader::SlSensorDataReader()
{
}

SlSensorDataReader::~SlSensorDataReader()
{
}

// the data fields a usable sensor must have
long SlTiltSensor_SupportsOrientation(ISensor* sensor)
{
	VARIANT_BOOL supported = VARIANT_FALSE;
	HRESULT hr = sensor->SupportsDataField(SENSOR_DATA_TYPE_ROTATION_MATRIX, &supported);
	if (SUCCEEDED(hr))
	{
		if (supported == VARIANT_FALSE)
		{
			return E_FAIL;
		}
		hr = sensor->SupportsDataField(SENSOR_DATA_TYPE_TIMESTAMP, &supported);
	}
	return hr;
}

// no report: the identity
HRESULT __stdcall SlOrientationSensorReader::SetDefault(void* out)
{
	float* const matrix = static_cast<SlOrientationReport*>(out)->m_matrix;
	matrix[0] = 1.0f;
	matrix[1] = 0.0f;
	matrix[2] = 0.0f;
	matrix[3] = 0.0f;
	matrix[5] = 0.0f;
	matrix[6] = 0.0f;
	matrix[7] = 0.0f;
	matrix[4] = 1.0f;
	matrix[8] = 1.0f;
	return S_OK;
}

// both readers' deleting destructor (one copy)
// the rotation matrix (a vector of bytes) and the timestamp
HRESULT __stdcall SlOrientationSensorReader::Read(ISensor* sensor, ISensorDataReport* report, void* out)
{
	if (sensor == 0 || report == 0)
	{
		return E_INVALIDARG;
	}
	SENSOR_ID id = GUID_NULL;
	HRESULT hr = sensor->GetID(&id);
	if (FAILED(hr))
	{
		return hr;
	}
	PROPVARIANT matrix;
	PropVariantInit(&matrix);
	PROPVARIANT time;
	PropVariantInit(&time);
	if (SUCCEEDED(report->GetSensorValue(SENSOR_DATA_TYPE_ROTATION_MATRIX, &matrix)) && matrix.vt == (VT_VECTOR | VT_UI1))
	{
		memcpy(out, matrix.caub.pElems, matrix.caub.cElems);
	}
	hr = report->GetSensorValue(SENSOR_DATA_TYPE_TIMESTAMP, &time);
	if (SUCCEEDED(hr))
	{
		static_cast<SlOrientationReport*>(out)->m_timestamp = static_cast<ULONGLONG>(time.filetime.dwLowDateTime) | (static_cast<ULONGLONG>(time.filetime.dwHighDateTime) << 32);
	}
	PropVariantClear(&matrix);
	PropVariantClear(&time);
	return hr;
}

long SlTiltSensor_SupportsAccelerometer(ISensor* sensor)
{
	VARIANT_BOOL supported = VARIANT_FALSE;
	sensor->SupportsDataField(SENSOR_DATA_TYPE_ACCELERATION_X_G, &supported);
	if (supported != VARIANT_FALSE)
	{
		HRESULT hr = sensor->SupportsDataField(SENSOR_DATA_TYPE_ACCELERATION_Y_G, &supported);
		if (FAILED(hr))
		{
			return hr;
		}
		if (supported != VARIANT_FALSE)
		{
			hr = sensor->SupportsDataField(SENSOR_DATA_TYPE_ACCELERATION_Z_G, &supported);
			if (FAILED(hr))
			{
				return hr;
			}
			if (supported != VARIANT_FALSE)
			{
				hr = sensor->SupportsDataField(SENSOR_DATA_TYPE_TIMESTAMP, &supported);
				if (FAILED(hr) || supported != VARIANT_FALSE)
				{
					return hr;
				}
			}
		}
	}
	return E_FAIL;
}

HRESULT __stdcall SlAccelerometerSensorReader::SetDefault(void* out)
{
	SlAccelerometerReport& data = *static_cast<SlAccelerometerReport*>(out);
	data.m_x = 0.0f;
	data.m_y = 0.0f;
	data.m_z = 0.0f;
	return S_OK;
}

// the acceleration in g along x, y and z, and the timestamp
HRESULT __stdcall SlAccelerometerSensorReader::Read(ISensor* sensor, ISensorDataReport* report, void* out)
{
	if (sensor == 0 || report == 0)
	{
		return E_INVALIDARG;
	}
	SENSOR_ID id = GUID_NULL;
	HRESULT hr = sensor->GetID(&id);
	if (FAILED(hr))
	{
		return hr;
	}
	SlAccelerometerReport& data = *static_cast<SlAccelerometerReport*>(out);
	PROPVARIANT value;
	PropVariantInit(&value);
	if (SUCCEEDED(report->GetSensorValue(SENSOR_DATA_TYPE_ACCELERATION_X_G, &value)))
	{
		data.m_x = static_cast<float>(value.dblVal);
	}
	PropVariantClear(&value);
	PropVariantInit(&value);
	if (SUCCEEDED(report->GetSensorValue(SENSOR_DATA_TYPE_ACCELERATION_Y_G, &value)))
	{
		data.m_y = static_cast<float>(value.dblVal);
	}
	PropVariantClear(&value);
	PropVariantInit(&value);
	if (SUCCEEDED(report->GetSensorValue(SENSOR_DATA_TYPE_ACCELERATION_Z_G, &value)))
	{
		data.m_z = static_cast<float>(value.dblVal);
	}
	PropVariantClear(&value);
	PROPVARIANT time;
	PropVariantInit(&time);
	hr = report->GetSensorValue(SENSOR_DATA_TYPE_TIMESTAMP, &time);
	if (SUCCEEDED(hr))
	{
		data.m_timestamp = static_cast<ULONGLONG>(time.filetime.dwLowDateTime) | (static_cast<ULONGLONG>(time.filetime.dwHighDateTime) << 32);
	}
	PropVariantClear(&time);
	return hr;
}

ULONG __stdcall SlTiltSensorEvents::AddRef()
{
	return ++m_refCount;
}

ULONG __stdcall SlTiltSensorEvents::Release()
{
	const ULONG count = --m_refCount;
	if (count == 0)
	{
		delete this;
	}
	return count;
}

HRESULT __stdcall SlTiltSensorEvents::OnDataUpdated(ISensor*, ISensorDataReport*)
{
	return E_NOTIMPL;
}

HRESULT __stdcall SlTiltSensorEvents::OnEvent(ISensor*, REFGUID, IPortableDeviceValues*)
{
	return E_NOTIMPL;
}

HRESULT __stdcall SlTiltSensorEvents::OnLeave(REFSENSOR_ID id)
{
	return m_pOwner->RemoveSensor(id);
}

// --- SlTiltSensorEvents: the sensors' event sink (only leaving is handled) ---

HRESULT __stdcall SlTiltSensorEvents::QueryInterface(REFIID iid, void** object)
{
	*object = 0;
	if (iid == __uuidof(ISensorEvents) || iid == IID_IUnknown)
	{
		*object = this;
		AddRef();
		return S_OK;
	}
	return E_NOINTERFACE;
}

SlTiltSensorEvents::SlTiltSensorEvents(SlTiltSensor_Platform* owner)
{
	m_refCount = 1;
	m_pOwner = owner;
}

// --- SlTiltReader: the tilt from one sensor (the accelerometer when there is one) ---

SlTiltReader::SlTiltReader(GUID orientationId, GUID accelerometerId)
{
	m_tilt[0] = 0.0f;
	m_tilt[1] = 0.0f;
	m_accelerometerId = accelerometerId;
	m_tilt[2] = 0.0f;
	m_acceleration[0] = 0.0f;
	m_acceleration[1] = 0.0f;
	m_acceleration[2] = 0.0f;
	m_orientationId = orientationId;
}

// from the accelerometer: the acceleration as (x, z, -y), the tilt about x from the normalised
// vector's z and y (in turns), about z from its x; from the orientation: each axis's elevation
// from the rotation matrix's first and last rows
void SlTiltReader::Update()
{
	SlSensorReport report;
	if (!(m_accelerometerId == GUID_NULL))
	{
		if (g_SlInput_Platform_tiltSensor->GetSensorState(m_accelerometerId) != SlTiltSensorState_Ready)
		{
			return;
		}
		g_SlInput_Platform_tiltSensor->GetData(m_accelerometerId, &report);
		m_acceleration[0] = report.m_accelerometer.m_x;
		m_acceleration[1] = report.m_accelerometer.m_z;
		m_acceleration[2] = -report.m_accelerometer.m_y;
		m_tilt[2] = 0.0f;
		SlSimdMath::SlVector4 down;
		SlSimdMath::Normalise3(SlSimdMath::SlVec(m_acceleration[0], m_acceleration[1], m_acceleration[2], 0.0f)).Store(down);
		const float sign = 0.0f < down.Y() ? 1.0f : -1.0f;
		m_tilt[1] = static_cast<float>(-sign * acosf(down.Z()) * 0.15915494f);
		m_tilt[0] = static_cast<float>(-asinf(down.X()) * 0.15915494f);
		return;
	}
	if (g_SlInput_Platform_tiltSensor->GetSensorState(m_orientationId) != SlTiltSensorState_Ready)
	{
		return;
	}
	g_SlInput_Platform_tiltSensor->GetData(m_orientationId, &report);
	const float* const m = report.m_orientation.m_matrix;
	const SlSimdMath::SlVector4 x = SlSimdMath::SlVec(m[0], m[1], m[2], 0.0f);
	const SlSimdMath::SlVector4 z = SlSimdMath::SlVec(m[6], m[7], m[8], 0.0f);
	m_tilt[0] = atan2f(x.Y(), sqrtf(x.X() * x.X() + x.Z() * x.Z()));
	m_tilt[1] = atan2f(z.Y(), sqrtf(z.X() * z.X() + z.Z() * z.Z()));
	m_tilt[2] = atan2f(z.X(), sqrtf(z.Y() * z.Y() + z.Z() * z.Z()));
}

SlTiltReader::~SlTiltReader()
{
}

// nothing to calibrate on the PC (folded empty body, 0x0075B850; guessed name)
void SlTiltReader::Calibrate()
{
}
