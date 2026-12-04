#pragma once
#include <QString>
#include <QTime>
#include <QVector>
#include <qDebug>
#include <QPointF>
#include <QMetaType>

#pragma region AudioBase

const double const_audio_pi = 3.1415926;

//一般音频文件默认的最大音量对应DB
const double const_audio_normalAudioFileMaxDB = 80.0;

//可以处理的音频文件类型
enum class EN_AudioFileType :int
{
	undefine,
	wav,
	mp3,
	flac,
	aac,
};

//一个音频文件格式的标签
struct ST_AudioFileTag
{
	QString				fileName;
	QString				filePath;
	EN_AudioFileType	fileType;
	QString			    CodecName;
	int					ChannelNum		= -1;
	QTime				Duration		= QTime();
	int					BitRate			= -1;
	int					sampleRate		= -1;
	int					BitBerSample	= -1;	//一个采样点有几个位，一般pcm16编码一个点有16位（2个字节）

	QString				Error;

};

const int const_PCMS16MaxAmplitude = 32768; // because minimum is -32768
const int const_PCMS16MinAmplitude = -32768; // because minimum is -32768

//读取的wav文件数值，文件里面记得就是这些，这里没有从pcm变成浮点数
struct ST_WavRawData
{
	ST_AudioFileTag		fileTag;
	QVector<int>		LeftChannel;
	QVector<int>		RightChannel;
};

//一个音频采样点
struct ST_AudioPoint
{
	//时间，单位是秒
	double pTime = 0;	

	//幅值，单位是最大振幅（位移量） 
	//对于pcm16而言
	//记录数值为32767	时，这里的幅值为1
	//记录数值为-32768	时，这里的幅值为-1
	double pVal = 0;	
};

//实际分析的对象
//包含原始文件标签
//不同声道的采样点具体信息
//每个采样点包含音频对应的时间和浮点振幅
struct ST_WavDoubleData
{
	ST_AudioFileTag		fileTag;

	QVector<ST_AudioPoint>		LeftChannel;
	QVector<ST_AudioPoint>		RightChannel;
};

Q_DECLARE_METATYPE(ST_WavDoubleData)

//音频信号数据
struct ST_AudioBaseSignalPara
{
	double	baseFrequency		= 100;			//基频频率
	double	startTime			= 0;			//开始时间（s）
	double	signalTimeLength	= 1;			//信号时间长度(s)
	double	amplitude			= 1;			//振幅（强度 μpa）
	int		sampleRate			= 44100;		//采样率
};

//音频信号结果
struct ST_AudioBaseSignal
{
	ST_AudioBaseSignalPara signalPara;
	QVector<ST_AudioPoint> vecPoint;
};

#pragma endregion


namespace AudioProtocol
{
	QString			boolToStr(bool state);
	QString			getFullWavFilePath(const ST_AudioFileTag & fileTag);
	QString			AudioFileTypeToStr(EN_AudioFileType fileType);
	EN_AudioFileType AudioFileSuffixToType(QString suffix);

	double fftRealToDB(double fftReal, double maxDb);
	double getFFTRealFromDB(double fftDB, double maxDb);
	double getRelativeDB(double realVal, double maxVal);


};
