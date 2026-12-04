#include "DataCenterManager.h"
#pragma execution_character_set("utf-8")

DataCenterManager* DataCenterManager::m_instance = nullptr;

DataCenterManager* DataCenterManager::instance()
{
	if (m_instance == nullptr)
	{
		m_instance = new DataCenterManager();
	}
	return m_instance;
}

DataCenterManager::DataCenterManager() :QObject(nullptr)
{

}

bool DataCenterManager::checkDataExist(EN_DataCenterAudioDataType dataType, QString Key)
{
	switch (dataType)
	{
	case EN_DataCenterAudioDataType::WavDoubleData:
	{
		auto MapPos = m_map_WavSig.find(Key);
		if (MapPos != m_map_WavSig.end())
		{
			return true;
		}
	}break;
	//case EN_DataCenterAudioDataType::STFTOutputData:
	//{
	//	auto MapPos = m_map_STFTOutput.find(Key);
	//	if (MapPos != m_map_STFTOutput.end())
	//	{
	//		return true;
	//	}
	//}break;
	}
	return false;
}

int DataCenterManager::getDaraFrameCount(EN_DataCenterAudioDataType dataType, QString Key)
{
	bool dataExist = checkDataExist(dataType, Key);
	if (!dataExist)
	{
		return -1;
	}

	switch (dataType)
	{
	case EN_DataCenterAudioDataType::WavDoubleData:
	{
		const ST_WavDoubleData& data = m_map_WavSig.find(Key).value();
		return data.LeftChannel.size();
	}break;
	//case EN_DataCenterAudioDataType::STFTOutputData:
	//{
	//	const ST_STFTOutputData& data = m_map_STFTOutput.find(Key).value();
	//	return data.vecOutput.size();
	//}break;
	}
	return -1;

}

QString DataCenterManager::getCurrentWavFileDir()
{
	return m_strLastestWavDir;
}


void DataCenterManager::slot_saveWavData(const ST_WavDoubleData& data, bool& saveState)
{
	if (data.LeftChannel.isEmpty())
	{
		saveState = false;
		return;
	}

	//double startMsec = data.LeftChannel[0].pTime * 1000;
	//double endMsec = data.LeftChannel.rbegin()->pTime * 1000;

	//QTime startTime = QTime(0, 0, 0).addMSecs(startMsec);
	//QTime endTime = QTime(0, 0, 0).addMSecs(endMsec);

	
	//QString SigName = QString("file : %1, %2 - %3")
	//	.arg(data.fileTag.fileName)
	//	.arg(startTime.toString("mm:ss"))
	//	.arg(endTime.toString("mm:ss"));
	

	QString SigName = QString("[%1]").arg(data.fileTag.fileName);

	m_map_WavSig.insert(SigName, data);

	m_strLastestWavDir = AudioProtocol::getFullWavFilePath(data.fileTag);

	saveState = true;
	emit sgn_WavDoubleDataSaved(SigName);
}

//QString  DataCenterManager::slot_saveSTFTData(ST_STFTOutputData& STFTOutputData, bool& saveState)
//{
//	QString DataCenterName;
//	if (STFTOutputData.vecOutput.isEmpty())
//	{
//		saveState = false;
//		return DataCenterName;
//	}
//
//	double startMsec = STFTOutputData.vecOutput[0].para.startTime * 1000;
//	double endMsec = STFTOutputData.vecOutput.rbegin()->para.startTime * 1000;
//
//	QTime startTime = QTime(0, 0, 0).addMSecs(startMsec);
//	QTime endTime = QTime(0, 0, 0).addMSecs(endMsec);
//
//
//	//DataCenterName = QString("STFT file : %1, %2 - %3")
//	//	.arg(STFTOutputData.InputPara.fileName)
//	//	.arg(startTime.toString("mm:ss"))
//	//	.arg(endTime.toString("mm:ss"));
//
//	//DataCenterName = QString(" %1, %2 - %3")
//	//	.arg(STFTOutputData.InputPara.fileName)
//	//	.arg(startTime.toString("mm:ss"))
//	//	.arg(endTime.toString("mm:ss"));
//
//	DataCenterName = QString("[%1]").arg(STFTOutputData.InputPara.fileName);
//
//	ST_STFTOutputData nullData;
//	m_map_STFTOutput.insert(DataCenterName, nullData);
//
//	ST_STFTOutputData& dataInMap = m_map_STFTOutput.find(DataCenterName).value();
//	AudioProtocol::duplicateSTFTData(STFTOutputData, dataInMap);
//	dataInMap.DatacenterName = DataCenterName;
//	saveState = true;
//
//	emit sgn_STFTDataSaved(DataCenterName);
//
//	return DataCenterName;
//}
