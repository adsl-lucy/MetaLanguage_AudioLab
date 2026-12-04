#include "LoadAudioFileWgt.h"
#include <QFileInfo>
#include <QDir>
#include "CenterProcessing/DataCenterManager.h"
#pragma execution_character_set("utf-8")

LoadAudioFileWgt::LoadAudioFileWgt(QWidget *parent)
	: QWidget(parent)
{
	ui.setupUi(this);

	initUi();
	initWavWgt();
	//initFFMpegManager();
	//slot_updateDeviceInfo();
	//connect(AudioEngine::instance(), &AudioEngine::sgn_loadRawDataState, this, &LoadAudioFileWgt::slot_loadRawDataState);
	//connect(AudioEngine::instance(), &AudioEngine::sgn_transFerRawDataState, this, &LoadAudioFileWgt::slot_transferDataState);
	//connect(AudioEngine::instance(), &AudioEngine::sgn_InputDeviceChanged, this, &LoadAudioFileWgt::slot_updateDeviceInfo);
	//connect(AudioEngine::instance(), &AudioEngine::sgn_OutputDeviceChanged, this, &LoadAudioFileWgt::slot_updateDeviceInfo);
	//connect(DataCenterManager::instance(), &DataCenterManager::sgn_WavDoubleDataSaved, this, &LoadAudioFileWgt::slot_wavDoubleDataSaved);
}

LoadAudioFileWgt::~LoadAudioFileWgt()
{}

void LoadAudioFileWgt::initUi()
{
	connect(ui.btn_selLoadFile,					&QPushButton::clicked, this, &LoadAudioFileWgt::slot_selFileBtnClicked);
	connect(ui.btn_transferIntoWavAndLoad,		&QPushButton::clicked, this, &LoadAudioFileWgt::slot_transferSelFileIntoWavAndLoad);
	connect(FFMpegManager::instance(), &FFMpegManager::sgn_transferDataState,
		this, &LoadAudioFileWgt::slot_transferDataState);
	connect(FFMpegManager::instance(), &FFMpegManager::sgn_loadRawDataState,
		this, &LoadAudioFileWgt::slot_loadRawDataState);
	connect(FFMpegManager::instance(), &FFMpegManager::sgn_pcmTransferDataState,
		this, &LoadAudioFileWgt::slot_transferDataState);
	connect(FFMpegManager::instance(), &FFMpegManager::sgn_wavDataReady,
		this, [this](const ST_WavDoubleData& data, bool success, const QString& error) {
			m_isConvertingPcm = false;
			ui.btn_selLoadFile->setEnabled(true);
			ui.btn_loadWavFile->setEnabled(true);
			if (success) {
				bool saveState = false;
				DataCenterManager::instance()->slot_saveWavData(data, saveState);
				ui.progressBar_loadData->setValue(100);
				ui.label_loadState->setText(QStringLiteral("载入成功：左声道 %1 个采样点，右声道 %2 个采样点")
					.arg(data.LeftChannel.size()).arg(data.RightChannel.size()));
				m_pWavWgt->loadWavData(data);
				const QString wavPath = QDir(data.fileTag.filePath).filePath(data.fileTag.fileName);
				m_pWavWgt->setPlaybackAvailable(m_pAudioPlaybackManager->setSource(wavPath));
			} else {
				ui.label_loadState->setText(QStringLiteral("载入失败：%1").arg(error));
			}
		});
	connect(FFMpegManager::instance(), &FFMpegManager::sgn_transferFinished,
		this, [this](bool success, const QString& resultFile) {
			ui.btn_selLoadFile->setEnabled(true);
			if (success) {
				selAndReadFileHead(resultFile);
				ui.label_loadState->setText(QStringLiteral("转换完成：%1").arg(resultFile));
			} else {
				ui.btn_transferIntoWavAndLoad->setEnabled(true);
			}
		});
	connect(ui.btn_loadWavFile, &QPushButton::clicked, this, &LoadAudioFileWgt::slot_loadWavFileBtnClicked);
	//connect(ui.btn_showAudioDeviceDialog,		&QPushButton::clicked, this, &LoadAudioFileWgt::slot_showAudioDeviceDialog);
}

void LoadAudioFileWgt::initWavWgt()
{
	m_pWavWgt = new WaveWgt(this);
	m_pAudioPlaybackManager = new AudioPlaybackManager(this);
	ui.VLayout_loadWavCht->insertWidget(0, m_pWavWgt);
	connect(m_pWavWgt, &WaveWgt::sgn_dataLoadState, this, &LoadAudioFileWgt::slot_chtLoadDataState);
	connect(m_pWavWgt, &WaveWgt::sgn_playBtnClicked,
		m_pAudioPlaybackManager, &AudioPlaybackManager::play);
	connect(m_pWavWgt, &WaveWgt::sgn_pauseBtnClicked,
		m_pAudioPlaybackManager, &AudioPlaybackManager::pause);
	connect(m_pWavWgt, &WaveWgt::sgn_stopBtnClicked,
		m_pAudioPlaybackManager, &AudioPlaybackManager::stop);
	connect(m_pWavWgt, &WaveWgt::sgn_jumpBtnClicked,
		m_pAudioPlaybackManager, &AudioPlaybackManager::seek);
	connect(m_pAudioPlaybackManager, &AudioPlaybackManager::sgn_positionChanged,
		m_pWavWgt, &WaveWgt::slot_playbackPositionChanged);
	connect(m_pAudioPlaybackManager, &AudioPlaybackManager::sgn_durationChanged,
		m_pWavWgt, &WaveWgt::slot_playbackDurationChanged);
	connect(m_pAudioPlaybackManager, &AudioPlaybackManager::sgn_playbackStateChanged,
		m_pWavWgt, &WaveWgt::slot_playbackStateChanged);
	connect(m_pAudioPlaybackManager, &AudioPlaybackManager::sgn_seekableChanged,
		m_pWavWgt, &WaveWgt::slot_seekableChanged);
	connect(m_pAudioPlaybackManager, &AudioPlaybackManager::sgn_outputDeviceChanged,
		this, [this](const QString&) { slot_updateDeviceInfo(); });
	connect(m_pAudioPlaybackManager, &AudioPlaybackManager::sgn_errorOccurred,
		this, [this](const QString& message) {
			ui.label_loadState->setText(QStringLiteral("播放失败：%1").arg(message));
		});
	slot_updateDeviceInfo();
}

void LoadAudioFileWgt::slot_selFileBtnClicked()
{
	QString loadDir = QApplication::applicationDirPath() + QString("/TestAudio");
	QString OpenFileDir = QFileDialog::getOpenFileName(this, tr("Open file"), loadDir, tr("Audio Files (*.mp3 *.flac *.wav)"));
	selAndReadFileHead(OpenFileDir);
}

void LoadAudioFileWgt::selAndReadFileHead(QString OpenFileDir)
{
    if (OpenFileDir.isEmpty())
        return;

	m_pAudioPlaybackManager->setSource({});
	m_pWavWgt->setPlaybackAvailable(false);

	ui.btn_loadWavFile->setEnabled(false);
	ui.btn_transferIntoWavAndLoad->setEnabled(false);
	ui.label_loadState->setText("导入状态：开始读取文件头状态");
	ui.label_loadState->repaint();

	bool loadState = false;
	const ST_AudioFileTag audioTag = FFMpegManager::instance()->readAudioMetadata(OpenFileDir, loadState);
	
	if (loadState)
	{
		ui.label_loadState->setText("导入状态：读取文件头成功");
		printWavFileTag(audioTag);
		m_currentSelFileTag = audioTag;
		ui.btn_loadWavFile->setEnabled(audioTag.fileType == EN_AudioFileType::wav);
		ui.btn_transferIntoWavAndLoad->setEnabled(audioTag.fileType == EN_AudioFileType::mp3 || audioTag.fileType == EN_AudioFileType::flac);
	}
	else
	{
		ui.label_loadState->setText("导入状态：读取文件头失败");
	}


}
void LoadAudioFileWgt::slot_transferSelFileIntoWavAndLoad()
{
	const QString targetPath = m_currentSelFileTag.filePath;
	const QString baseName = QFileInfo(m_currentSelFileTag.fileName).completeBaseName();
	if (targetPath.isEmpty() || baseName.isEmpty()) return;
	const QString resultFile = QDir(targetPath).filePath(baseName + QStringLiteral(".wav"));

	if (QFile::exists(resultFile) &&
		QMessageBox::question(this, QStringLiteral("转换结果已存在"),
			QStringLiteral("%1 已存在，是否替换？").arg(resultFile),
			QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes)
		return;

	ui.btn_loadWavFile->setEnabled(false);
	ui.btn_transferIntoWavAndLoad->setEnabled(false);
	ui.btn_selLoadFile->setEnabled(false);
	ui.progressBar_loadData->setValue(0);
	ui.label_loadState->setText(QStringLiteral("正在转换为 WAV..."));
	if (!FFMpegManager::instance()->transferIntoWavFormat(m_currentSelFileTag, targetPath, resultFile)) {
		ui.btn_selLoadFile->setEnabled(true);
		ui.btn_transferIntoWavAndLoad->setEnabled(true);
	}
}

void LoadAudioFileWgt::slot_loadWavFileBtnClicked()
{
	const QString fullFilePath = AudioProtocol::getFullWavFilePath(m_currentSelFileTag);
	if (m_currentSelFileTag.fileType != EN_AudioFileType::wav || !QFileInfo::exists(fullFilePath)) {
		ui.label_loadState->setText(QStringLiteral("载入失败：WAV 文件不存在"));
		return;
	}

	m_isConvertingPcm = true;
	ui.btn_loadWavFile->setEnabled(false);
	ui.btn_selLoadFile->setEnabled(false);
	ui.progressBar_loadData->setValue(0);
	ui.label_loadState->setText(QStringLiteral("正在读取 WAV 采样数据..."));
	if (!FFMpegManager::instance()->loadWavAsDoubleAsync(fullFilePath, m_currentSelFileTag)) {
		m_isConvertingPcm = false;
		ui.btn_loadWavFile->setEnabled(true);
		ui.btn_selLoadFile->setEnabled(true);
		ui.label_loadState->setText(QStringLiteral("载入失败：已有读取任务正在执行"));
	}

}

void LoadAudioFileWgt::printWavFileTag(const ST_AudioFileTag& data)
{
	ui.label_selFileName->setText(QString("文件名: %1").arg(data.fileName));
	ui.label_selFilePath->setText(QString("文件路径: %1").arg(data.filePath));
	ui.label_selFileType->setText(QString("文件类型: %1").arg(AudioProtocol::AudioFileTypeToStr(data.fileType)));
	ui.label_selFileChannelNum->setText(QString("通道数：%1").arg(data.ChannelNum));
	ui.label_selFileDuration->setText(QString("持续时间：%1").arg(data.Duration.toString("mm:ss.zzz")));
	ui.label_selFileBitRate->setText(QString("比特率：%1").arg(data.BitRate));
	ui.label_selFileSampleRate->setText(QString("采样率：%1").arg(data.sampleRate));
	ui.label_selFileBitPerSample->setText(QString("比特深度：%1").arg(data.BitBerSample));
}

void LoadAudioFileWgt::slot_showAudioDeviceDialog()
{
	//AudioEngine::instance()->showAudioDeviceDialog();
}

void LoadAudioFileWgt::slot_updateDeviceInfo()
{
	//const QAudioDeviceInfo& inputDev = AudioEngine::instance()->getCurrentInputDevice();
	//const QAudioDeviceInfo& outputDev = AudioEngine::instance()->getCurrentOutputDevice();

	//ui.label_currentInputDevice->setText(QString("输入设备：%1").arg(inputDev.deviceName()));
	ui.label_currentOutputDevice->setText(QStringLiteral("输出设备：%1")
		.arg(m_pAudioPlaybackManager->currentOutputDeviceName()));
}

void LoadAudioFileWgt::slot_wavDoubleDataSaved(QString dataKey)
{
	if (ui.checkBox_autoGenSTFTResult->isChecked() && this->isVisible())
	{
		emit sgn_autoGenSTFTData(dataKey);
	}
}

void LoadAudioFileWgt::slot_loadRawDataState(int currentByte, int totalByte, bool error, QString errStr)
{
	if (error)
	{
		ui.label_loadState->setText(QString("导入状态：%1").arg(errStr));
		ui.progressBar_loadData->setValue(0);
	}
	else
	{
		const int percentage = totalByte > 0 ? static_cast<int>(100.0 * currentByte / totalByte) : 0;
		ui.label_loadState->setText(QStringLiteral("读取 PCM16：%1%").arg(percentage));
		ui.progressBar_loadData->setValue(percentage);
	}
}
void LoadAudioFileWgt::slot_transferDataState(bool isLeftCh, int percentage, bool error, QString errStr)
{
	if (error)
	{
		ui.label_loadState->setText(QStringLiteral("转换失败：%1").arg(errStr));
		ui.progressBar_loadData->setValue(0);
	}
	else
	{
		if (m_isConvertingPcm)
			ui.label_loadState->setText(QStringLiteral("PCM16 转 double：%1声道 %2%")
				.arg(isLeftCh ? QStringLiteral("左") : QStringLiteral("右")).arg(percentage));
		else
			ui.label_loadState->setText(QStringLiteral("转换进度：%1%").arg(percentage));
		ui.progressBar_loadData->setValue(percentage);
	}
}

void LoadAudioFileWgt::slot_chtLoadDataState(int percentage, QString msg)
{
	ui.label_loadState->setText(msg);
	ui.progressBar_loadData->setValue(percentage);
}
