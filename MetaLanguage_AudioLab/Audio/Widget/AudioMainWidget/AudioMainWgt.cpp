#include "AudioMainWgt.h"

AudioMainWgt::AudioMainWgt(QWidget *parent)
	: QWidget(parent)
{
	ui.setupUi(this);

	m_pLoadAudioFileWgt = new LoadAudioFileWgt(this);
	ui.VLayout_AudioFileOpenTab->insertWidget(0, m_pLoadAudioFileWgt);

	//m_pSTFTWgt = new STFTWgt(this);
	//ui.VLayout_STFT->insertWidget(0, m_pSTFTWgt);

	//connect(m_pLoadAudioFileWgt, &LoadAudioFileWgt::sgn_autoGenSTFTData, this, [=](QString dataKey)
		//{
			//ui.tabWidget->setCurrentIndex(1);
			//m_pSTFTWgt->slot_AudoGenSTFTData(dataKey);
		//});

}

AudioMainWgt::~AudioMainWgt()
{}
