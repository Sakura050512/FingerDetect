
// FingerDlg.h: 头文件
//
#include"CZKFPEngX.h"
#pragma once

#include <direct.h>  // for _mkdir()
#define TEMP_DIR "temp\\"  //临时文件夹,用于存放指纹入库前的所有中间处理结果
#define DB_DIR "Database\\"  //指纹库文件夹
#define DB_INDEX_TXT "Database\\index.txt"  //指纹库索引文件

void InitDatabase(); //创建并初始化指纹库
void InitFile(char* filename); //创建并初始化文件

// CFingerDlg 对话框
class CFingerDlg : public CDialogEx
{
	// 构造
public:
	CFingerDlg(CWnd* pParent = nullptr);	// 标准构造函数
	CZKFPEngX m_zkfpEng;
	BOOL m_bConnected;
	BOOL m_bShuttingDown;  // 添加关闭标志
// 对话框数据
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_FINGER_DIALOG };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV 支持


// 实现
protected:
	HICON m_hIcon;

	CString m_name;
	CStatic m_picCtrl2;
	CStatic m_picCtrl1;
	CStatic m_staticInfo;
	CStatic m_staticStatusBar;  // 状态栏控件
	int m_minuCount;
	
	// 结果显示状态：0-普通，1-成功(绿色)，2-失败(红色)
	int m_nResultStatus;
	CBrush m_brushSuccess;  // 成功时的背景画刷
	CBrush m_brushFailed;   // 失败时的背景画刷
	CBrush m_brushNormal;   // 普通状态的背景画刷
	
	// 界面美化画刷
	CBrush m_brushDlgBg;      // 对话框背景画刷
	CBrush m_brushStatusBar;  // 状态栏背景画刷
	CBrush m_brushGroupBox;   // 分组框背景画刷
	CFont m_fontTitle;        // 标题字体
	
	// 生成的消息映射函数
	virtual BOOL OnInitDialog();
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);  // 控件颜色处理
	afx_msg void OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT lpDrawItemStruct);  // 自绘按钮
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);  // 渐变背景
	DECLARE_MESSAGE_MAP()
	DECLARE_EVENTSINK_MAP()
	afx_msg void OnImageReceivedZkfpengx(BOOL FAR* AImagValid);
	
public:
	void UpdateStatusBar(LPCTSTR lpszStatus);  // 更新状态栏
	void SetResultStatus(int nStatus);  // 设置结果状态（影响文字颜色）
public:
	afx_msg void OnBnClickedBtnExit();
	afx_msg void OnBnClickedBtnConnect();
	afx_msg void OnBnClickedBtnDisconnect();
	afx_msg void OnBnClickedBtnCapture();
	afx_msg void OnBnClickedBtnStep1();
	afx_msg void OnBnClickedBtnDatabase();
	afx_msg void OnBnClickedBtnStep2();
	afx_msg void OnBnClickedBtnStep3();
	afx_msg void OnBnClickedBtnStep4();
	afx_msg void OnBnClickedBtnStep5();
	afx_msg void OnBnClickedBtnStep6();
	afx_msg void OnBnClickedBtnStep7();
	afx_msg void OnBnClickedBtnStep8();
	afx_msg void OnBnClickedBtnStep9();
	afx_msg void OnBnClickedBtnStep10();
	afx_msg void OnBnClickedBtnStep11();
	afx_msg void OnBnClickedBtnStep12a();
	afx_msg void OnBnClickedBtnStep12b();
	afx_msg void OnBnClickedBtnRegister();
	afx_msg void OnBnClickedBtnAddImage();
	afx_msg void OnBnClickedBtnMatchImage();
	afx_msg void OnBnClickedBtnIdentify();
};
