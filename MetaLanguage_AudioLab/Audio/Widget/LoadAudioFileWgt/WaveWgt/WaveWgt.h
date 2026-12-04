#pragma once

#include <QWidget>
#include <QtCharts>

#include "./ui_WaveWgt.h"
#include "Audio/protocol/protocol_audio.h"
#include "Audio/Widget/LoadAudioFileWgt/VolumnBar/VolumnBarWgt.h"
//#include "../../../CenterProcessing/DataCenter/DataCenterManager.h"

//缩放度：整个图像容纳的时间长度
//当缩放长度大于整个音频长度时，这个枚举不会生效
enum class EN_ZoomRate : int
{
	null	= 0,		
	Ms100	= 1,
	Ms200	= 2,
	Ms500	= 3,
	Sec1	= 4,
	Sec2	= 5,
	Sec5	= 6,
	Sec10	= 7,
	Sec30	= 8,
	Min1	= 9,
	Min5	= 10,
	All		= 11,
};


//波形图 自带数据存储功能
class WaveWgt : public QWidget
{
	Q_OBJECT

public:
	WaveWgt(QWidget *parent = nullptr);
	~WaveWgt();

public:
	void loadWavData(const ST_WavDoubleData& data);
	void setPlaybackAvailable(bool available);

public:signals:
	void sgn_dataLoadState(int percentage,QString msg);

	void sgn_playBtnClicked();
	void sgn_pauseBtnClicked();
	void sgn_jumpBtnClicked(qint64 positionMs);
	void sgn_stopBtnClicked();

	void sgn_saveWavData(ST_WavDoubleData& data, bool& saveState);

public slots:
	void slot_playBtnClicked();
	void slot_pauseBtnClicked();
	void slot_stopBtnClicked();
	void slot_playbackPositionChanged(qint64 positionMs);
	void slot_playbackDurationChanged(qint64 durationMs);
	void slot_playbackStateChanged(bool playing);
	void slot_seekableChanged(bool seekable);

protected:
	void initUi();
	void initVolumnBar();
	void initLeftChart();
	void initRightChart();

	//控制面板可操作性
	void setPannelEnable(bool state);
	//存储数据
	void loadData(const ST_WavDoubleData& data);
	//把数据写入图表
	void loadDataIntoCht(const EN_ZoomRate newZoomRate,QTime startTime,QTime endTime);

	void resetPannel();
	void resetLoadTimeEdit();

	void generateVolumnMap();


	int getZoomRateMsec(const EN_ZoomRate rate);
	QString getZoomRateStr(const EN_ZoomRate rate);
	void resetMaxZoomRate();
	void resetZoomSlider();
	EN_ZoomRate getSliderZoomRate(int value);
	void updateZoomSliderLabel();

	void resetWndPosScrollBar(const EN_ZoomRate newZoomRate);
	void updateWndPosScrollBarLabel();
	void chartWndPosChanged(QTime startTime, QTime endTime);

protected slots:
	void slot_windowLengthSliderMove(int value);
	void slot_WndPosScrollBarMove(int value);
	void slot_reloadBtnClicked();
	void slot_reloadAllBtnClicked();
	void slot_loadDataToDCenterBtnClicked();
	void slot_updateVolumn(qint64 positionMs);
	void slot_seekSliderReleased();




private:
	Ui::WaveWgtClass ui;

	QLineSeries*	m_leftCht_series_1DWave		= nullptr;
	QValueAxis*		m_leftCht_axis_x_1DWave		= nullptr;
	QValueAxis*		m_leftCht_axis_y_1DWave		= nullptr;
	QChart*			m_leftCht					= nullptr;
	QChartView*		m_leftCht_chtView_1DWave	= nullptr;

	QLineSeries*	m_rightCht_series_1DWave	= nullptr;
	QValueAxis*		m_rightCht_axis_x_1DWave	= nullptr;
	QValueAxis*		m_rightCht_axis_y_1DWave	= nullptr;
	QChart*			m_rightCht					= nullptr;
	QChartView*		m_rightCht_chtView_1DWave	= nullptr;

	ST_WavDoubleData m_data;

	EN_ZoomRate m_nMaxZoomRate = EN_ZoomRate::null;//整个窗口允许的最大比例，如果整个音频都小于500Ms 大于200Ms，那么窗口的最大尺寸就是500Ms
	EN_ZoomRate m_nCurrentZoomRate = EN_ZoomRate::null;

	QTime m_WndPosStartTime = QTime(0, 0, 0);
	QTime m_WndPosEndTime	= QTime(0, 0, 0);

	QTime m_chtLoadStartTime = QTime(0, 0, 0);
	QTime m_chtLoadEndTime	= QTime(0, 0, 0);

	int			m_nVolumnUpdateIntervalMs = 20;
	VolumnBarWgt* m_pVolumnBar = nullptr;

	QMap<int, double> m_mapMsecVolumn;
	bool m_playbackAvailable = false;
	bool m_playbackSeekable = false;
	bool m_isPlaying = false;
};
