#include "./protocol_audio.h"

QString AudioProtocol::boolToStr(bool state)
{
	return state ? QString("true") : QString("false");
}

QString AudioProtocol::getFullWavFilePath(const ST_AudioFileTag& fileTag)
{
		return fileTag.filePath + "/" + fileTag.fileName;
}

QString AudioProtocol::AudioFileTypeToStr(EN_AudioFileType fileType)
{
	switch (fileType)
	{
		case EN_AudioFileType::wav		:return QString("wav");
		case EN_AudioFileType::mp3		:return QString("mp3");
		case EN_AudioFileType::flac		:return QString("flac");
		case EN_AudioFileType::aac		:return QString("aac");
	}
	return QString("undefine");
}

EN_AudioFileType AudioProtocol::AudioFileSuffixToType(QString suffix)
{
	EN_AudioFileType fileType;

	if (suffix == QString("wav"))
	{
		fileType = EN_AudioFileType::wav;
	}
	else if (suffix == QString("mp3"))
	{
		fileType = EN_AudioFileType::mp3;
	}
	else if (suffix == QString("flac"))
	{
		fileType = EN_AudioFileType::flac;
	}
	else if(suffix == QString("aac"))
	{
		fileType = EN_AudioFileType::aac;
	}
	else
	{
		fileType = EN_AudioFileType::undefine;
	}

	return fileType;
}

double AudioProtocol::fftRealToDB(double fftReal, double maxDb)
{
	if (fftReal > 1.0)
	{
		return maxDb;
	}
	else if (fftReal <= 0)
	{
		return 0;
	}

	double RelativeDB = 20 * log10(fftReal / 1.0);
	double AbsoluteDB = RelativeDB + maxDb;
	return AbsoluteDB;
}

double AudioProtocol::getRelativeDB(double realVal, double maxVal)
{
	double RelativeDB = 20 * log10(realVal / maxVal);
	return RelativeDB;
}

double AudioProtocol::getFFTRealFromDB(double fftDB, double maxDb)
{
	double power = (fftDB - maxDb) / 20.0;
	double FFTReal = pow(10, power);
	return FFTReal;
}
