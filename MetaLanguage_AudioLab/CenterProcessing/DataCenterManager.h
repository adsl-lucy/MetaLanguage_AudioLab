#pragma once

#include <QObject>
#include <QMap>
#include <Audio/protocol/protocol_audio.h>

//数据中心数据类型
enum class EN_DataCenterAudioDataType :int
{
	WavDoubleData,
	STFTOutputData,
};

//存储数据用的，没啥特别的功能
class DataCenterManager : public  QObject
{
	Q_OBJECT
public:
	static DataCenterManager* instance();
protected:
	DataCenterManager();
	static DataCenterManager* m_instance;

#pragma region audio Data
public:
	bool checkDataExist(EN_DataCenterAudioDataType dataType, QString Key);
	int  getDaraFrameCount(EN_DataCenterAudioDataType dataType, QString Key);

	//获得当前wav文件的地址
	QString getCurrentWavFileDir();

	const QMap<QString, ST_WavDoubleData>& getWavSigMap() { return m_map_WavSig; };
	//const QMap<QString, ST_STFTOutputData>& getSTFTOutputMap() { return m_map_STFTOutput; };


public:signals:

	void sgn_WavDoubleDataSaved(QString dataKey);
	//通知其他对象存储了新的数据
	//调用存储接口的对象不要接这个信号，不然直接递归爆炸
	void sgn_STFTDataSaved(QString dataKey);

public slots:
	void slot_saveWavData(const ST_WavDoubleData& data, bool& saveState);

	//这个数据很大(2-5G)，所以生成之后会立刻删除输入数据，然后返回存储数据的key
	//QString slot_saveSTFTData(ST_STFTOutputData& STFTOutputData, bool& saveState);

private:
	//存储的数据Key就是文件名
	QMap<QString, ST_WavDoubleData>					m_map_WavSig;
	//QMap<QString, ST_STFTOutputData>				m_map_STFTOutput;

	//最新存储的wav文件
	QString m_strLastestWavDir;
#pragma endregion
};