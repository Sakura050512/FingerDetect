
// FingerDlg.cpp: 实现文件
//

#include "pch.h"
#include "framework.h"
#include "Finger.h"
#include "FingerDlg.h"
#include "afxdialogex.h"
#include "CZKFPEngX.h"
#ifdef _DEBUG
#define new DEBUG_NEW
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <fstream>
#include <iomanip>
using namespace std;

// CFingerDlg 对话框

// 前向声明
int Enroll(char* regName, char* srcImgFile, char* outImgFile, char* info, bool bSaveImg);
int Identify(char* srcImgFile, char* outImgFile, char* info, bool bSaveImg);

void InitDatabase()//创建并初始化指纹库
{
	_mkdir(TEMP_DIR);//创建临时文件夹
	_mkdir(DB_DIR);//创建指纹库文件夹
	InitFile(DB_INDEX_TXT);//创建索引文件
}

void InitFile(char* filename)//创建并初始化文件
{
	// 修复：检查文件是否存在，如果已存在则不操作，避免清空已有数据
	FILE* index = NULL;
	errno_t err;
	
	// 先尝试以读取模式打开，检查文件是否存在
	err = fopen_s(&index, filename, "r");
	if (err == 0 && index != NULL)
	{
		// 文件已存在，关闭文件，不进行任何操作（避免清空已有数据）
		fclose(index);
		return;
	}
	
	// 文件不存在，创建新文件
	err = fopen_s(&index, filename, "w");
	if (err != 0 || index == NULL) {
		// 打开失败的处理逻辑
		printf("文件创建失败！错误码: %d\n", err);
		return;
	}
	
	// 创建空文件后立即关闭
	fclose(index);
}

CFingerDlg::CFingerDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_FINGER_DIALOG, pParent)
	, m_bConnected(FALSE)  // 添加这个初始化
	, m_bShuttingDown(FALSE)
	, m_nResultStatus(0)  // 普通状态
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}
void CFingerDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_STATIC_INFO, m_staticInfo);
	DDX_Control(pDX, IDC_STATIC_IMG_1, m_picCtrl1);
	DDX_Control(pDX, IDC_STATIC_IMG_2, m_picCtrl2);
	DDX_Text(pDX, IDC_EDIT_NAME, m_name);
	DDX_Control(pDX, IDC_ZKFPENGX, m_zkfpEng);
	DDX_Control(pDX, IDC_STATIC_STATUSBAR, m_staticStatusBar);
}

BEGIN_MESSAGE_MAP(CFingerDlg, CDialogEx)
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_WM_CTLCOLOR()
	ON_WM_DRAWITEM()
	ON_WM_ERASEBKGND()
	ON_BN_CLICKED(IDC_BTN_EXIT, &CFingerDlg::OnBnClickedBtnExit)
	ON_BN_CLICKED(IDC_BTN_CONNECT, &CFingerDlg::OnBnClickedBtnConnect)
	ON_BN_CLICKED(IDC_BTN_DISCONNECT, &CFingerDlg::OnBnClickedBtnDisconnect)
	ON_BN_CLICKED(IDC_BTN_CAPTURE, &CFingerDlg::OnBnClickedBtnCapture)
	ON_BN_CLICKED(IDC_BTN_STEP_1, &CFingerDlg::OnBnClickedBtnStep1)
	ON_BN_CLICKED(IDC_BTN_DATABASE, &CFingerDlg::OnBnClickedBtnDatabase)
	ON_BN_CLICKED(IDC_BTN_STEP_2, &CFingerDlg::OnBnClickedBtnStep2)
	ON_BN_CLICKED(IDC_BTN_STEP_3, &CFingerDlg::OnBnClickedBtnStep3)
	ON_BN_CLICKED(IDC_BTN_STEP_4, &CFingerDlg::OnBnClickedBtnStep4)
	ON_BN_CLICKED(IDC_BTN_STEP_5, &CFingerDlg::OnBnClickedBtnStep5)
	ON_BN_CLICKED(IDC_BTN_STEP_6, &CFingerDlg::OnBnClickedBtnStep6)
	ON_BN_CLICKED(IDC_BTN_STEP_7, &CFingerDlg::OnBnClickedBtnStep7)
	ON_BN_CLICKED(IDC_BTN_STEP_8, &CFingerDlg::OnBnClickedBtnStep8)
	ON_BN_CLICKED(IDC_BTN_STEP_9, &CFingerDlg::OnBnClickedBtnStep9)
	ON_BN_CLICKED(IDC_BTN_STEP_10, &CFingerDlg::OnBnClickedBtnStep10)
	ON_BN_CLICKED(IDC_BTN_STEP_11, &CFingerDlg::OnBnClickedBtnStep11)
	ON_BN_CLICKED(IDC_BTN_STEP_12A, &CFingerDlg::OnBnClickedBtnStep12a)
	ON_BN_CLICKED(IDC_BTN_STEP_12B, &CFingerDlg::OnBnClickedBtnStep12b)
	ON_BN_CLICKED(IDC_BTN_REGISTER, &CFingerDlg::OnBnClickedBtnRegister)
	ON_BN_CLICKED(IDC_BTN_ADD_IMAGE, &CFingerDlg::OnBnClickedBtnAddImage)
	ON_BN_CLICKED(IDC_BTN_MATCH_IMAGE, &CFingerDlg::OnBnClickedBtnMatchImage)
	ON_BN_CLICKED(IDC_BTN_IDENTIFY, &CFingerDlg::OnBnClickedBtnIdentify)
END_MESSAGE_MAP()
BEGIN_EVENTSINK_MAP(CFingerDlg, CDialog)
	ON_EVENT(CFingerDlg, IDC_ZKFPENGX, 8, OnImageReceivedZkfpengx, VTS_PBOOL)
END_EVENTSINK_MAP()


// CFingerDlg 消息处理程序

BOOL CFingerDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// 设置此对话框的图标。  当应用程序主窗口不是对话框时，框架将自动
	//  执行此操作
	SetIcon(m_hIcon, TRUE);			// 设置大图标
	SetIcon(m_hIcon, FALSE);		// 设置小图标

	srand((unsigned int)time(NULL));

	// TODO: 在此添加额外的初始化代码
	InitDatabase();
	
	// 初始化颜色画刷（用于结果状态显示）
	m_brushSuccess.CreateSolidBrush(RGB(232, 255, 232));  // 浅绿色背景
	m_brushFailed.CreateSolidBrush(RGB(255, 232, 232));   // 浅红色背景
	m_brushNormal.CreateSolidBrush(RGB(200, 210, 225));   // 浅蓝灰背景（与渐变协调）
	m_nResultStatus = 0;  // 普通状态
	
	// 初始化界面美化画刷（科技蓝主题）
	m_brushDlgBg.CreateSolidBrush(RGB(235, 242, 250));     // 对话框背景：浅蓝灰
	m_brushStatusBar.CreateSolidBrush(RGB(0, 90, 158));    // 状态栏背景：深蓝色
	m_brushGroupBox.CreateSolidBrush(RGB(235, 242, 250));  // 分组框背景：同对话框
	
	// 创建标题字体
	m_fontTitle.CreateFont(
		25, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
		DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
		CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, _T("Microsoft YaHei UI"));
	
	// 设置信息显示控件字体
	m_staticInfo.SetFont(&m_fontTitle);
	
	// 初始化状态栏
	UpdateStatusBar(_T("就绪 - 请点击[启动]连接采集器"));
	
	return TRUE;  // 除非将焦点设置到控件，否则返回 TRUE
}

// 如果向对话框添加最小化按钮，则需要下面的代码
//  来绘制该图标。  对于使用文档/视图模型的 MFC 应用程序，
//  这将由框架自动完成。

void CFingerDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // 用于绘制的设备上下文

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// 使图标在工作区矩形中居中
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// 绘制图标
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialogEx::OnPaint();
	}
}

//当用户拖动最小化窗口时系统调用此函数取得光标
//显示。
HCURSOR CFingerDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}



void CFingerDlg::OnBnClickedBtnExit()
{
	// TODO: 在此添加控件通知处理程序代码
	OnOK();
}


void CFingerDlg::OnBnClickedBtnConnect()
{
	// TODO: 在此添加控件通知处理程序代码
	m_bShuttingDown = FALSE;  // 重置关闭标志

	if (m_zkfpEng.InitEngine() == 0)
	{
		m_bConnected = TRUE;
		// 启动采集模式，使采集器能够实时显示指纹图像
		m_zkfpEng.BeginEnroll();
		UpdateStatusBar(_T("采集器已连接 - 请放置手指"));
		SetResultStatus(0);  // 重置状态
		m_staticInfo.SetWindowText(_T("采集器连接成功，请放置手指"));
		MessageBox(_T("采集器连接成功."), _T("提示"));
	}
	else
	{
		m_bConnected = FALSE;
		UpdateStatusBar(_T("采集器连接失败"));
		SetResultStatus(2);  // 失败状态
		m_staticInfo.SetWindowText(_T("采集器连接失败，请检查设备"));
		MessageBox(_T("采集器连接失败."), _T("提示"));
	}
}
void CFingerDlg::OnImageReceivedZkfpengx(BOOL FAR* AImageValid)
{
	if (m_bShuttingDown)
		return;

	try
	{
		// 检查连接状态
		if (!m_bConnected)
		{
			return;
		}

		// 注意：即使AImageValid为false，也可能有图像数据，所以不直接返回
		// 而是继续检查图像尺寸来判断是否有有效图像

		// 获取控件的客户区域
		CRect rect;
		m_picCtrl1.GetClientRect(&rect);
		
		// 检查控件大小是否有效
		if (rect.Width() <= 0 || rect.Height() <= 0)
		{
			return;
		}
		
		// 获取控件的设备上下文
		CDC* pDC = m_picCtrl1.GetWindowDC();
		if (pDC == NULL)
		{
			return;
		}

		// 获取图像尺寸
		int imgWidth = m_zkfpEng.get_ImageWidth();
		int imgHeight = m_zkfpEng.get_ImageHeight();
		
		// 如果图像尺寸无效，填充背景并返回
		// 注意：如果图像尺寸为0，可能是采集器还没有检测到手指，这是正常的
		if (imgWidth <= 0 || imgHeight <= 0)
		{
			// 填充背景色（表示等待手指）
			CBrush brush(RGB(240, 240, 240));
			pDC->FillRect(&rect, &brush);
			m_picCtrl1.ReleaseDC(pDC);
			m_picCtrl1.Invalidate(false);
			return;
		}

		// 创建内存DC用于图像拉伸
		CDC memDC;
		if (!memDC.CreateCompatibleDC(pDC))
		{
			m_picCtrl1.ReleaseDC(pDC);
			return;
		}

		// 创建位图
		CBitmap bitmap;
		if (!bitmap.CreateCompatibleBitmap(pDC, rect.Width(), rect.Height()))
		{
			memDC.DeleteDC();
			m_picCtrl1.ReleaseDC(pDC);
			return;
		}

		CBitmap* pOldBitmap = memDC.SelectObject(&bitmap);
		
		// 填充背景色
		CBrush brush(RGB(240, 240, 240));
		memDC.FillRect(&rect, &brush);
		
		// 计算图像在控件中的显示区域（保持宽高比）
		int ctrlWidth = rect.Width();
		int ctrlHeight = rect.Height();
		int displayWidth, displayHeight, displayX, displayY;
		
		// 计算缩放比例，保持宽高比
		double scaleX = (double)ctrlWidth / imgWidth;
		double scaleY = (double)ctrlHeight / imgHeight;
		double scale = (scaleX < scaleY) ? scaleX : scaleY;
		
		displayWidth = (int)(imgWidth * scale);
		displayHeight = (int)(imgHeight * scale);
		displayX = (ctrlWidth - displayWidth) / 2;
		displayY = (ctrlHeight - displayHeight) / 2;
		
		// 绘制原始图像到内存DC
		HDC hdc = memDC.m_hDC;
		m_zkfpEng.PrintImageAt((long)hdc, displayX, displayY, displayWidth, displayHeight);
		
		// 将内存DC内容复制到控件DC
		pDC->BitBlt(0, 0, rect.Width(), rect.Height(), &memDC, 0, 0, SRCCOPY);
		
		// 清理
		memDC.SelectObject(pOldBitmap);
		bitmap.DeleteObject();
		memDC.DeleteDC();
		
		m_picCtrl1.ReleaseDC(pDC);
		m_picCtrl1.Invalidate(false);
	}
	catch (...)
	{
		TRACE(_T("Exception in image received event\n"));
	}
}

//参数：picCtrl(图像控件), filename(图像文件路径)
wchar_t* ToWideChar(char* str)  //多字节字符串转换为 Unicode 宽字符串
{
	int num = MultiByteToWideChar(0, 0, str, -1, NULL, 0);
	wchar_t* wideStr = new wchar_t[num];
	MultiByteToWideChar(0, 0, str, -1, wideStr, num);
	return wideStr;
}
int ShowImageInCtrl(CStatic& picCtrl, char* filename)
{
	//载入图像
	CImage image;
	HRESULT hResult = image.Load(ToWideChar(filename));
	
	//检查图像是否加载成功
	if (FAILED(hResult) || image.IsNull())
	{
		//图像加载失败，清空显示区域
		CRect rect;
		picCtrl.GetClientRect(&rect);
		CDC* pDc = picCtrl.GetWindowDC();
		pDc->FillSolidRect(&rect, RGB(240, 240, 240)); // 填充灰色背景
		picCtrl.Invalidate(false);
		picCtrl.ReleaseDC(pDc);
		return -1; // 返回错误代码
	}

	//获得图像参数
	int width = image.GetWidth();//图像宽度
	int height = image.GetHeight();//图像高度

	//设置显示区域
	CRect rect;//定义矩形对象
	picCtrl.GetClientRect(&rect); //获得 picture 控件所在的矩形区域
	CDC* pDc = picCtrl.GetWindowDC();//获得 picture 控件的设备环境句柄
	SetStretchBltMode(pDc->m_hDC, STRETCH_HALFTONE);//设置位图拉伸模式

	//显示图像
	image.StretchBlt(pDc->m_hDC, rect, SRCCOPY); //将图像画到 Picture 控件表示的矩形区域

	//更新控件显示
	picCtrl.Invalidate(false);

	//释放变量空间
	image.Destroy();
	picCtrl.ReleaseDC(pDc);//释放 picture 控件的设备环境句柄

	return 0;
}

//显示空白图像（浅灰色背景）
//picCtrl(图像显示控件)
void ShowBlankImage(CStatic& picCtrl)
{
	// 获取控件大小
	CRect rect;
	picCtrl.GetClientRect(&rect);
	// 创建DC和位图
	CClientDC dc(&picCtrl);
	CDC memDC;
	memDC.CreateCompatibleDC(&dc);
	CBitmap bitmap;
	bitmap.CreateCompatibleBitmap(&dc, rect.Width(), rect.Height());
	CBitmap* pOldBitmap = memDC.SelectObject(&bitmap);
	// 用浅灰色填充
	CBrush brush(RGB(240, 240, 240));
	memDC.FillRect(&rect, &brush);
	// 设置到控件
	picCtrl.SetBitmap((HBITMAP)bitmap.Detach());
	memDC.SelectObject(pOldBitmap);
}


void CFingerDlg::OnBnClickedBtnDisconnect()
{
	// TODO: 在此添加控件通知处理程序代码
	m_bShuttingDown = TRUE;  // 首先设置关闭标志
	m_bConnected = FALSE;

	// 给一点时间让任何正在进行的事件处理完成
	Sleep(100);

	// 然后调用EndEngine
	m_zkfpEng.EndEngine();
	
	// 更新界面状态
	UpdateStatusBar(_T("采集器已断开 - 请点击\"启动\"重新连接"));
	SetResultStatus(0);
	m_staticInfo.SetWindowText(_T("等待操作..."));
}


void CFingerDlg::OnBnClickedBtnCapture()
{
	// TODO: 在此添加控件通知处理程序代码

	// 创建文件保存对话框
	CFileDialog fileDlg(FALSE,                    // FALSE 表示保存对话框
		_T("bmp"),                 // 默认扩展名
		_T("fingerprint.bmp"),     // 默认文件名
		OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, // 标志
		_T("BMP 文件 (*.bmp)|*.bmp|所有文件 (*.*)|*.*||"), // 过滤器
		this);                     // 父窗口

// 设置对话框标题
	fileDlg.m_ofn.lpstrTitle = _T("保存指纹图像");

	// 显示文件对话框
	if (fileDlg.DoModal() == IDOK)
	{
		CString filePath = fileDlg.GetPathName();

		if (fileDlg.GetFileExt().IsEmpty())
		{
			filePath += _T(".bmp");
		}

		try
		{
			m_zkfpEng.SaveBitmap(filePath);

			// 自动复制为项目根目录下的capt.bmp
			CString captPath = _T(".\\capt.bmp");
			if (CopyFile(filePath, captPath, FALSE))
			{
				CString msg;
				msg.Format(_T("指纹图像已保存并复制为 capt.bmp\n现在可以执行Step1操作"));
				MessageBox(msg, _T("保存成功"), MB_ICONINFORMATION);
			}
			else
			{
				MessageBox(_T("保存成功，但复制为capt.bmp失败"), _T("警告"), MB_ICONWARNING);
			}
		}
		catch (...)
		{
			MessageBox(_T("保存指纹图像失败！"), _T("错误"), MB_ICONERROR);
		}
	}
}
int ReadBMPImgFilePara(char* fileName, int& width, int& height, int& depth)
{
	//载入图像
	CImage image;
	HRESULT hResult = image.Load(ToWideChar(fileName));
	if (FAILED(hResult) || image.IsNull())//图像损坏或文件不存在等因素均可导致载入失败
	{
		return -1;
	}

	//获得图像参数
	width = image.GetWidth();//获得以像素为单位的图像宽度
	height = image.GetHeight();//获得以像素为单位的图像高度
	depth = image.GetBPP();//获得以 bit为单位的图像深度(每个像素的位数)

	if (depth != 8)//目前系统仅支持8位位图,其他类型位图暂不支持
	{
		return -2;
	}

	//释放变量空间
	image.Destroy();

	return 0;
}
int ReadBMPImgFileData(char* fileName, unsigned char* data)
{
	//载入图像
	CImage image;
	HRESULT hResult = image.Load(ToWideChar(fileName));
	if (FAILED(hResult) || image.IsNull())//图像损坏或文件不存在等因素均可导致载入失败
	{
		return -1;
	}

	//获得图像参数
	int width = image.GetWidth();//获得以像素为单位的图像宽度
	int height = image.GetHeight();//获得以像素为单位的图像高度
	int depth = image.GetBPP();//获得以 bit为单位的图像深度(每个像素的位数)

	if (depth != 8)//目前系统仅支持8位位图,其他类型位图暂不支持
	{
		return -2;
	}

	//初始化结果数组
	memset(data, 0, width * height);

	//读取图像数据
	int pitch = image.GetPitch();//每行首像素的地址偏移量
	unsigned char* pData1 = (unsigned char*)image.GetBits();//图像位图数据区地址
	unsigned char* pData2 = data;
	unsigned char gray = 0;
	unsigned char* pRow1, * pRow2, * pPix1, * pPix2;

	for (int y = 0; y < height; y++)//逐行扫描
	{
		pRow1 = pData1 + pitch * y;
		pRow2 = pData2 + width * y;
		for (int x = 0; x < width; x++)//逐列扫描
		{
			//获得源图像素灰度值
			pPix1 = pRow1 + x;
			gray = *pPix1;

			//保存到结果数组
			pPix2 = pRow2 + x;
			*pPix2 = gray;
		}//end for(x)
	}//end for(y)

	//释放变量空间
	image.Destroy();

	return 0;
}

//dstFile(目标文件),data(无符号字符型数据数组),width(图像宽度),height(图像高度)
int SaveDataToTextFile(char* dstFile, unsigned char* data, int width, int height)
{
	//打开目标文件
	ofstream fout(dstFile, ios::out); //使用覆盖写入方法
	if (!fout) // or if( fout.fail() )
	{
		return -1;
	}

	//按指定格式向文件写入数据
	int space = 5; //每个无符号字符型数据均用5个字符位等宽存储
	for (int i = 0; i < height * width; i++)//遍历数组
	{
		fout << setw(space) << int(data[i]);//等宽写入数据
		if (i % width == (width - 1))//行尾
		{
			fout << endl;//换行
		}
	}

	//关闭文件
	fout.close();

	return 0;
}
//dstFile(目标文件),data(浮点型数据数组),width(图像宽度),height(图像高度)
int SaveDataToTextFile(char* dstFile, float* data, int width, int height)
{
	//打开目标文件
	ofstream fout(dstFile, ios::out); //使用覆盖写入方法
	if (!fout) // or if( fout.fail() )
	{
		return -1;
	}

	//按指定格式向文件写入数据
	int preci = 6;//每个浮点型数据均保留6个小数位
	int space = 16;//每个浮点型数据均用16个字符位等宽存储
	fout.precision(preci);
	for (int i = 0; i < height * width; i++)//遍历数组
	{
		fout << " " << setw(space) << data[i];//等宽写入数据
		if (i % width == (width - 1))//行尾
		{
			fout << endl;//换行
		}
	}

	//关闭文件
	fout.close();

	return 0;
}

#define STEP_IMG_1 "temp\\Step1_Source.bmp"
#define STEP_TXT_1 "temp\\Step1_Source.txt"

//载入图像单步测试
//info(返回操作结果状态,成功时返回图像参数信息,失败时返回错误提示信息)
int Step1_LoadBmpImage(char* info)
{
	//选择图像
	char filename[MAX_PATH] = "capt.bmp";

	//复制图像
	CopyFile(ToWideChar(filename), ToWideChar(STEP_IMG_1), false);

	//读取图像参数并检测有效性
	int iWidth, iHeight, iDepth;
	int flag = ReadBMPImgFilePara(filename, iWidth, iHeight, iDepth);
	if (flag != 0)
	{
		sprintf_s(info, MAX_PATH, "图像加载失败！");
		return -1;
	}

	//读取图像数据
	unsigned char* data = new unsigned char[iWidth * iHeight];
	flag = ReadBMPImgFileData(filename, data);
	if (flag != 0)
	{
		sprintf_s(info, MAX_PATH, "图像数据读取失败.");
		delete[] data;//释放内存
		return -2;
	}

	//保存数据(TXT 文件)
	flag = SaveDataToTextFile(STEP_TXT_1, data, iWidth, iHeight);
	if (flag != 0)
	{
		sprintf_s(info, MAX_PATH, "数据保存失败.");
		delete[] data;//释放内存
		return -3;
	}

	//返回图像参数信息
	sprintf_s(info, MAX_PATH, "源图[%s], 宽度[%d], 高度[%d], 深度[%d b]",
		filename, iWidth, iHeight, iDepth);

	//释放内存
	delete[] data;

	return 0;
}

void CFingerDlg::OnBnClickedBtnStep1()
{
	// TODO: 在此添加控件通知处理程序代码
	//初始化操作结果信息
	char info[MAX_PATH] = { 0 };

	//载入图像
	Step1_LoadBmpImage(info);

	//显示操作结果信息
	m_staticInfo.SetWindowText(ToWideChar(info));

	//显示图像
	ShowImageInCtrl(m_picCtrl1, STEP_IMG_1);
}

void GetDatabaseInfo(char* info) //获取指纹库统计信息
{
	int count = 0; // 记录计数器
	char name[MAX_PATH] = { 0 }; //登记人姓名
	char srcFile[MAX_PATH] = { 0 }; //指纹图像文件
	char mdlFile[MAX_PATH] = { 0 }; //指纹特征文件

	FILE* index = nullptr;
	errno_t err;

	err = fopen_s(&index, DB_INDEX_TXT, "r");

	if (err != 0) {
		printf("无法打开文件 %s 进行读取，错误码：%d\n", DB_INDEX_TXT, err);
		sprintf_s(info, MAX_PATH, "无法访问指纹库");
		return;
	}

	// 逐行读取文件并计数
	int pNo;
	while (fscanf_s(index, "%d  %s  %s  %s\n",
		&pNo,
		srcFile, sizeof(srcFile),
		mdlFile, sizeof(mdlFile),
		name, sizeof(name)) == 4) // 检查是否成功读取了4个字段
	{
		count++;
	}

	fclose(index);

	// 根据计数结果显示相应信息
	if (count == 0)
	{
		sprintf_s(info, MAX_PATH, "当前指纹库为空");
	}
	else
	{
		sprintf_s(info, MAX_PATH, "当前指纹库中共有 %d 条记录", count);
	}
}

void CFingerDlg::OnBnClickedBtnDatabase()
{
	// TODO: 在此添加控件通知处理程序代码
	char info[MAX_PATH] = { 0 };//初始化显示信息
	GetDatabaseInfo(info);//获取指纹库信息
	m_staticInfo.SetWindowText(ToWideChar(info));//显示指纹库信息
}


// -------------------  3.7  ---------------------------
//从文本文件读取无符号字符类型的图像位图数据
int ReadDataFromTextFile(char* srcFile, unsigned char* data, int iWidth, int iHeight)
{
	ifstream fin(srcFile, ios::in);
	if (!fin)
		return -1;
	int d = 0;
	for (int i = 0; i < iHeight * iWidth; i++)
	{
		fin >> d;
		data[i] = (unsigned char)d;
	}
	fin.close();
	return 0;
}
//从文本文件读取浮点数类型的其他数据
int ReadDataFromTextFile(char* srcFile, float* data, int iWidth, int iHeight)
{
	ifstream fin(srcFile, ios::in);
	if (!fin)
		return -1;
	for (int i = 0; i < iHeight * iWidth; i++)
	{
		fin >> data[i];
	}
	fin.close();
	return 0;
}

// -------------------  3.8  ---------------------------
//使用冒泡法对数组进行升序排序//参数: data(数组),dsize(数组长度) 
void Sort(unsigned char* data, int dsize)
{
	unsigned char temp = 0;
	for (int i = 0; i < dsize; i++)
	{
		for (int j = dsize - 1; j > i; j--)
		{
			if (data[j] < data[j - 1])//升序排序
			{
				temp = data[j];
				data[j] = data[j - 1];
				data[j - 1] = temp;
			}
		}
	}
}
int MidFilter(unsigned char* ucImg, unsigned char* ucDstImg, int iWidth, int iHeight)
{
	//Step1:结果图像数据初始化
	memset(ucDstImg, 0, iWidth * iHeight);
	//Step2: 中心区域滤波(使用3*3邻域)
	unsigned char* pUp, * pDown, * pImg;//用来确定3*3邻域的3个图像数据指针(下文南"邻域指针")
	unsigned char x[9];//3*3邻域图像数据数组
	for (int i = 1; i < iHeight - 1; i++)//遍历第2行到倒数第2行
	{
		//初始化邻域指针
		pUp = ucImg + (i - 1) * iWidth;
		pImg = ucImg + i * iWidth;
		pDown = ucImg + (i + 1) * iWidth;

		for (int j = 1; j < iWidth - 1; j++)//遍历第2列到倒数第2列
		{
			//移动邻域指针
			pUp++;
			pImg++;
			pDown++;
			//获取 3*3邻域数据	
			x[0] = *(pUp - 1);
			x[1] = *(pImg - 1);
			x[2] = *(pDown - 1);

			x[3] = *pUp;
			x[4] = *pImg;
			x[5] = *pDown;

			x[6] = *(pUp + 1);
			x[7] = *(pImg + 1);
			x[8] = *(pDown + 1);

			//数组排序 
			Sort(x, 9);

			//结果图像数据取邻域中值
			*(ucDstImg + i * iWidth + j) = x[4];
		}
	}
	//Step3:第1行和最后1行滤波(使用2*3邻域)
	//第1行
	pDown = ucImg + iWidth;//邻域指针初始化
	for (int j = 1; j < iWidth - 1; j++)//第1行遍历第2列到倒数第2列
	{
		//获取 2*3邻域数据 
		x[0] = *(ucImg + j - 1);
		x[1] = *(ucImg + j);
		x[2] = *(ucImg + j + 1);

		x[3] = *(pDown + j - 1);
		x[4] = *(pDown + j);
		x[5] = *(pDown + j + 1);

		//数组排序 
		Sort(x, 6);

		//结果取中值
		*(ucDstImg + j) = x[3];
	}

	//最后1行(倒数第1行)
	pUp = ucImg + iWidth * (iHeight - 2);//邻域指针初始化 
	pDown = ucImg + iWidth * (iHeight - 1);//邻域指针初始化
	for (int j = 1; j < iWidth - 1; j++)//最后1行遍历第2列到倒数第2列
	{
		//获取 2*3邻域数据
		x[0] = *(pDown + j - 1);
		x[1] = *(pDown + j);
		x[2] = *(pDown + j + 1);

		x[3] = *(pUp + j - 1);
		x[4] = *(pUp + j);
		x[5] = *(pUp + j + 1);
		//数组排序 
		Sort(x, 6);

		//结果取中值
		*(ucDstImg + iWidth * (iHeight - 1) + j) = x[3];
	}
	//Step4:4个角点滤波(使用2*2邻域)

	//左上角点
	x[0] = *(ucImg);//获取 2*2邻域数据 
	x[1] = *(ucImg + 1);
	x[2] = *(ucImg + iWidth);
	x[3] = *(ucImg + iWidth + 1);
	Sort(x, 4);//数组排序
	*(ucDstImg) = x[2];//结果取中值

	//右上角点
	x[0] = *(ucImg + iWidth - 1);//获取 2*2邻域数据 
	x[1] = *(ucImg + iWidth - 2);
	x[2] = *(ucImg + 2 * iWidth - 1);
	x[3] = *(ucImg + 2 * iWidth - 2);
	Sort(x, 4);
	*(ucDstImg + iWidth - 1) = x[2];//结果取中值

	//左下角点
	x[0] = *(ucImg + (iHeight - 1) * iWidth);//获取 2*2邻域数据 
	x[1] = *(ucImg + (iHeight - 2) * iWidth);
	x[2] = *(ucImg + (iHeight - 1) * iWidth + 1);
	x[3] = *(ucImg + (iHeight - 2) * iWidth + 1);
	Sort(x, 4);//数组排序
	*(ucDstImg + (iHeight - 1) * iWidth) = x[2];//结果取中值

	//右下角点
	x[0] = *(ucImg + (iHeight - 0) * iWidth - 1);//获取2*2邻域数据 
	x[1] = *(ucImg + (iHeight - 1) * iWidth - 1);
	x[2] = *(ucImg + (iHeight - 0) * iWidth - 2);
	x[3] = *(ucImg + (iHeight - 1) * iWidth - 2);
	Sort(x, 4);//数组排序
	*(ucDstImg + (iHeight - 0) * iWidth - 1) = x[2];//结果取中值

	return 0;
}
//将位图数据写入 BMP图像文件
//dstFileName(目标文件名),pusImgData(待保存数据数组)
int WriteBMPImgFile(char* dstFileName, unsigned char** pusImgData)
{
	FILE* fp = nullptr;
	errno_t err = fopen_s(&fp, dstFileName, "r+b");
	if (err != 0 || !fp)
		return -1;

	//读取图像参数信息
	int imgType, iWidth, iHeight;//图像深度/宽度/高度 
	int iStartPos = 0;//位图数据区起始地址 
	fseek(fp, 10L, SEEK_SET);
	fread((char*)(&iStartPos), 4, 1, fp);//获取位图数据区起始地址(以字节为单位) 
	fseek(fp, 18L, SEEK_SET);
	fread((char*)(&iWidth), 4, 1, fp);//获取图像宽度(以像素为单位) 
	fread((char*)(&iHeight), 4, 1, fp);//获取图像高度(以像素为单位) 
	unsigned short temp;
	fseek(fp, 28L, SEEK_SET);
	fread((char*)(&temp), 2, 1, fp);//获取图像深度(每个像素的位数,以位为单位) 
	imgType = temp;
	if (imgType != 8)//目前仅支持8位BMP位图图像
		return -2;

	//向数据区写入数据
	unsigned char* usImgData = *pusImgData;//待保存数据数组地址
	int iWidthInFile = 0;//文件中每行像素宽度/长度(以字节为单位) 
	if (iWidth % 4 > 0)
		iWidthInFile = iWidth - iWidth % 4 + 4;
	else
		iWidthInFile = iWidth;
	for (int i = iHeight - 1; i >= 0; i--)//从最后一行到第一行倒序存储
	{
		fseek(fp, iStartPos, SEEK_SET);//定位行首地址	
		fwrite((usImgData + i * iWidth), 1, iWidth, fp);//写入一行数据 
		iStartPos += iWidthInFile;//调整行首地址
	}
	//关闭文件 
	fclose(fp);
	return 0;
}

//保存数据到BMP 图像文件
//srcFile(源文件名),dstFile(目标文件名),data(待保存数据数组)
int SaveDataToImageFile(char* srcFile, char* dstFile, unsigned char* data)
{
	//文件复制
	CopyFile(ToWideChar(srcFile), ToWideChar(dstFile), false);
	//写入数据
	WriteBMPImgFile(dstFile, &data);

	return 0;
}
//保存数据到图像文件
//srcFile(源文件名),dstFile(目标文件名),data(待保存数据数组),scale(转换比例) 
int SaveDataToImageFile(char* srcFile, char* dstFile, float* data, float scale)
{
	//读取图像参数
	int iWidth, iHeight, iDepth;//图像宽度/高度/深度
	ReadBMPImgFilePara(srcFile, iWidth, iHeight, iDepth);

	//文件复制
	CopyFile(ToWideChar(srcFile), ToWideChar(dstFile), false);

	//数据转换
	unsigned char* tmpData = new unsigned char[iWidth * iHeight];
	for (int i = 0; i<int(iWidth * iHeight); i++)
	{
		tmpData[i] = unsigned char((scale * data[i]));
	}
	//写入数据
	WriteBMPImgFile(dstFile, &tmpData);

	//释放内存空间 
	delete[] tmpData;

	return 0;
}

#define STEP_TXT_2	"temp\\Step2_MidFilter.txt"	
#define STEP_IMG_2	"temp\\Step2_MidFilter.bmp"
//中值滤波单步测试
//参数:info(返回操作成功或失败提示信息) 
int Step2_MidFilter(char* info)
{
	//设置输入输出文件名
	char srcTxtFile[MAX_PATH] = { STEP_TXT_1 };//源数据文件名
	char srcImgFile[MAX_PATH] = { STEP_IMG_1 };//源图文件名	3	
	char dstTxtFile[MAX_PATH] = { STEP_TXT_2 };//结果数据文件名 
	char dstImgFile[MAX_PATH] = { STEP_IMG_2 };//结果图文件名

	//读取图像参数
	int iWidth, iHeight, iDepth; //图像宽度/高度/深度
	ReadBMPImgFilePara(srcImgFile, iWidth, iHeight, iDepth);
	//读取源数据
	unsigned char* image1 = new unsigned char[iWidth * iHeight];
	ReadDataFromTextFile(srcTxtFile, image1, iWidth, iHeight);
	//中值滤波
	unsigned char* image2 = new unsigned char[iWidth * iHeight];
	MidFilter(image1, image2, iWidth, iHeight);

	//保存结果数据(TXT文件)
	SaveDataToTextFile(dstTxtFile, image2, iWidth, iHeight);

	//保存结果图像(BMP文件,仅用于显示)
	SaveDataToImageFile(srcImgFile, dstImgFile, image2);

	//释放内存空间 
	delete[] image1;
	delete[] image2;

	//返回操作成败状态
	sprintf_s(info, MAX_PATH, "完成中值滤波.");
	return 0;
}


void CFingerDlg::OnBnClickedBtnStep2()
{
	//初始化操作结果信息
	char info[MAX_PATH] = { 0 };

	//中值滤波
	Step2_MidFilter(info);

	//显示操作结果信息
	m_staticInfo.SetWindowText(ToWideChar(info));

	//显示图像
	ShowImageInCtrl(m_picCtrl1, STEP_IMG_1);//显示输入图像
	ShowImageInCtrl(m_picCtrl2, STEP_IMG_2);//显示输出图像

}

//--------------------  3.9  ----------------------
//直方图均衡化
//ucImg(源图数据),ucNormImg(结果图数据),iWidth(图像宽度),Height(图像高度)
int HistoNormalize(unsigned char* ucImg, unsigned char* ucNormImg, int iWidth, int iHeight)
{
	//构建源图灰度直方图
	unsigned int Histogram[256];

	memset(Histogram, 0, 256 * sizeof(int));
	for (int i = 0; i < iHeight; i++)
	{
		for (int j = 0; j < iWidth; j++)
		{
			Histogram[ucImg[i * iWidth + j]]++;

		}
	}

	//计算源图的灰度均值和方差 
	double dMean = 0;
	for (int i = 1; i < 255; i++)
	{
		dMean += i * Histogram[i];
	}
	dMean = int(dMean / (iWidth * iHeight));
	double dSigma = 0;
	for (int i = 0; i < 255; i++) {
		dSigma += Histogram[i] * (i - dMean) * (i - dMean);
	}
	dSigma /= (iWidth * iHeight);
	dSigma = sqrt(dSigma);

	//对各像素进行均衡化操作
	double dMean0 = 128, dSigma0 = 128;//预设灰度均值和方差(此处均设128) 
	double dCoeff = dSigma0 / dSigma;//转换系数 
	for (int i = 0; i < iHeight; i++)
	{
		for (int j = 0; j < iWidth; j++)
		{
			double dVal = ucImg[i * iWidth + j];
			dVal = dMean0 + dCoeff * (dVal - dMean0);
			if (dVal < 0)
				dVal = 0;
			else if (dVal > 255)
				dVal = 255;
			ucNormImg[i * iWidth + j] = (unsigned char)dVal;
		}
	}
	return 0;
}
#define STEP_TXT_3	"temp\\Step3_Normalize.txt"
#define STEP_IMG_3	"temp\\Step3_Normalize.bmp"
//直方图均衡化单步测试
//参数: info(返回操作成功或失败提示信息) 
int Step3_Normalize(char* info)
{
	//设置输入输出文件名
	char srcTxtFile[MAX_PATH] = { STEP_TXT_2 };//源数据文件名 
	char srcImgFile[MAX_PATH] = { STEP_IMG_2 };//源图文件名 
	char dstTxtFile[MAX_PATH] = { STEP_TXT_3 };//结果数据文件名 
	char dstImgFile[MAX_PATH] = { STEP_IMG_3 };//结果图文件名

	//读取图像参数
	int iWidth, iHeight, iDepth;//图像宽度/高度/深度
	ReadBMPImgFilePara(srcImgFile, iWidth, iHeight, iDepth);

	//读取源数据
	unsigned char* image1 = new unsigned char[iWidth * iHeight];
	ReadDataFromTextFile(srcTxtFile, image1, iWidth, iHeight);

	//直方图均衡化
	unsigned char* image2 = new unsigned char[iWidth * iHeight];
	HistoNormalize(image1, image2, iWidth, iHeight);

	//保存结果数据(TXT文件)
	SaveDataToTextFile(dstTxtFile, image2, iWidth, iHeight);

	//保存结果图像(BMP 文件,仅用于显示)
	SaveDataToImageFile(srcImgFile, dstImgFile, image2);

	//释放空间 
	delete[] image1;
	delete[] image2;

	//返回操作成败状态
	sprintf_s(info, MAX_PATH, "完成直方图均衡化");
	return 0;
}



void CFingerDlg::OnBnClickedBtnStep3()
{
	//初始化操作结果信息
	char info[MAX_PATH] = { 0 };

	//直方图均衡化
	Step3_Normalize(info);

	//显示操作结果信息
	m_staticInfo.SetWindowText(ToWideChar(info));

	//显示图像
	ShowImageInCtrl(m_picCtrl1, STEP_IMG_2);//显示输入图像 
	ShowImageInCtrl(m_picCtrl2, STEP_IMG_3);//显示输出图像
}


//-----------------------------------3.11------------------------------------------------
//指纹脊线方向计算
int ImgDirection(unsigned char* ucImg, float* fDirc, int iWidth, int iHeight)
{
	// 参数有效性检测(改进点）
	if (ucImg == NULL) {
		fprintf(stderr, "错误：输入图像数据数组为空指针！\n");
		return -1;
	}

	if (fDirc == NULL) {
		fprintf(stderr, "错误：输出方向数据数组为空指针！\n");
		return -1;
	}

	if (iWidth <= 0) {
		fprintf(stderr, "错误：图像宽度无效（%d），必须大于0！\n", iWidth);
		return -1;
	}

	if (iHeight <= 0) {
		fprintf(stderr, "错误：图像高度无效（%d），必须大于0！\n", iHeight);
		return -1;
	}
	//////////////////////


	//定义变量
	const int  SEMISIZ = 7;//领域窗口区域半径
	int dx[SEMISIZ * 2 + 1][SEMISIZ * 2 + 1];
	int dy[SEMISIZ * 2 + 1][SEMISIZ * 2 + 1];
	float fx, fy;

	//结果初始化
	memset(fDirc, 0, iWidth * iHeight * sizeof(float));

	//计算每一像素的脊线方向值
	for (int y = SEMISIZ + 1; y < iHeight - SEMISIZ - 1; y++)
	{
		for (int x = SEMISIZ + 1; x < iWidth - SEMISIZ + 1; x++)
		{
			//计算以当前像素为中心的领域窗口区内每一像素的梯度
			for (int j = 0; j < SEMISIZ * 2 + 1; j++)
			{
				for (int i = 0; i < SEMISIZ * 2 + 1; i++)
				{
					int index1 = (y + j - SEMISIZ) * iWidth + x + i - SEMISIZ;
					int index2 = (y + j - SEMISIZ) * iWidth + x + i - SEMISIZ - 1;
					int index3 = (y + j - SEMISIZ - 1) * iWidth + x + i - SEMISIZ;
					dx[i][j] = int(ucImg[index1] - ucImg[index2]);
					dy[i][j] = int(ucImg[index1] - ucImg[index3]);
				}
			}

			//计算当前像素的脊线方向值
			fx = 0.0;
			fy = 0.0;
			for (int j = 0; j < SEMISIZ * 2 + 1; j++)
			{
				for (int i = 0; i < SEMISIZ * 2 + 1; i++)
				{
					fx += 2 * dx[i][j] * dy[i][j];
					fy += (dx[i][j] * dx[i][j] - dy[i][j] * dy[i][j]);
				}
			}
			fDirc[y * iWidth + x] = atan2(fx, fy);
		}
	}
	return 0;
}


//脊线方向低通滤波
//fDirc(脊线方向原始数据),f'tfDirc(脊线方向滤波结果数据),iWidth(图像宽度),iHeight(图像高度)
int DircLowPass(float* fDirc, float* fFitDirc, int iWidth, int iHeight)
{

	// 参数有效性检测（改进点）
	if (fDirc == nullptr) {
		printf("错误：输入数据数组 fDirc 为空指针！\n");
		return -1;
	}
	if (fFitDirc == nullptr) {
		printf("错误：输出数据数组 fFitDirc 为空指针！\n");
		return -1;
	}
	if (iWidth <= 0) {
		printf("错误：图像宽度 iWidth(%d) 无效！\n", iWidth);
		return -1;
	}
	if (iHeight <= 0) {
		printf("错误：图像高度 iHeight(%d) 无效！\n", iHeight);
		return -1;
	}
	/////////////////////////////////////
	//定义变量
	const int DIR_FILTER_SIZE = 2;
	int blocksize = 2 * DIR_FILTER_SIZE + 1;
	int imgsize = iWidth * iHeight;

	// 检查图像尺寸是否足够进行滤波处理（改进点）
	if (iWidth < blocksize || iHeight < blocksize) {
		printf("错误：图像尺寸(%dx%d)太小，无法进行%dx%d滤波处理！\n",
			iWidth, iHeight, blocksize, blocksize);
		return -1;
	}

	float* filter = new float[blocksize * blocksize];//使用 5*5 滤波器
	float* phix = new float[imgsize];
	float* phiy = new float[imgsize];
	float* phi2x = new float[imgsize];
	float* phi2y = new float[imgsize];

	//结果初始化
	memset(fFitDirc, 0, sizeof(float) * iWidth * iHeight);

	//设置 5*5 高斯低通滤波器模板
	float tempSum = 0.0;
	for (int y = 0; y < blocksize; y++)
	{
		for (int x = 0; x < blocksize; x++)
		{
			filter[y * blocksize + x] = (float)(blocksize - (abs(DIR_FILTER_SIZE - x) + abs(DIR_FILTER_SIZE - y)));
			tempSum += filter[y * blocksize + x];
		}
	}

	for (int y = 0; y < blocksize; y++)
	{
		for (int x = 0; x < blocksize; x++)
		{
			filter[y * blocksize + x] /= tempSum;
		}
	}

	//计算各像素点的方向正弦值和余弦值
	for (int y = 0; y < iHeight; y++)
	{
		for (int x = 0; x < iWidth; x++)
		{
			phix[y * iWidth + x] = cos(fDirc[y * iWidth + x]);
			phiy[y * iWidth + x] = sin(fDirc[y * iWidth + x]);
		}
	}

	//对所有像素进行方向低通滤波
	memset(phi2x, 0, sizeof(float) * imgsize);
	memset(phi2y, 0, sizeof(float) * imgsize);

	float nx, ny;
	int val;

	for (int y = 0; y < iHeight - blocksize; y++) //逐行遍历(除去边缘区段)
	{
		for (int x = 0; x < iWidth - blocksize; x++)//逐列遍历(除去边缘区域)
		{
			//对当前像素为中心的滤波窗口内的所有像素值进行加权累加
			nx = 0.0;
			ny = 0.0;
			for (int j = 0; j < blocksize; j++)
			{
				for (int i = 0; i < blocksize; i++)
				{
					val = (x + i) + (j + y) * iWidth;
					nx += filter[j * blocksize + i] * phix[val]; //方向余弦加权累加
					ny += filter[j * blocksize + i] * phiy[val]; //方向正弦加权累加
				}
			}

			//将累加结果作为当前像素的新的方向正弦值和余弦值
			val = x + y * iWidth;
			phi2x[val] = nx;
			phi2y[val] = ny;
		}
	}

	//根据加权累加结果,计算各像素的方向滤波结果值
	for (int y = 0; y < iHeight - blocksize; y++)
	{
		for (int x = 0; x < iWidth - blocksize; x++)
		{
			val = x + y * iWidth;
			fFitDirc[val] = atan2(phi2y[val], phi2x[val]) * 0.5;
		}
	}

	delete[] phi2y;
	delete[] phi2x;
	delete[] phiy;
	delete[] phix;

	return 0;
}

#define STEP_IMG_4 "temp\\Step4_Direction.bmp"
#define STEP_TXT_4 "temp\\Step4_Direction.txt"

//指纹背线方向计算单步测试（改进点后）
//参数:info(返回操作成功或失败提示信息)
int Step4_Direction(char* info)
{
	//设置输入输出文件名
	char srcTxtFile[MAX_PATH] = STEP_TXT_3; //源数据文件名
	char srcImgFile[MAX_PATH] = STEP_IMG_3; //源图文件名
	char dstTxtFile[MAX_PATH] = STEP_TXT_4; //结果数据文件名
	char dstImgFile[MAX_PATH] = STEP_IMG_4; //结果图文件名

	//读取图像参数
	int iWidth, iHeight, iDepth; //图像宽度/高度/深度
	if (ReadBMPImgFilePara(srcImgFile, iWidth, iHeight, iDepth) != 0) {
		sprintf_s(info, MAX_PATH, "错误：读取图像参数失败");
		return -1;
	}

	//读取源数据
	unsigned char* image1 = new unsigned char[iWidth * iHeight];
	if (ReadDataFromTextFile(srcTxtFile, image1, iWidth, iHeight) != 0) {
		sprintf_s(info, MAX_PATH, "错误：读取源数据失败");
		delete[] image1;
		return -1;
	}

	//方向计算
	float* tmpDirections = new float[iWidth * iHeight];
	if (ImgDirection(image1, tmpDirections, iWidth, iHeight) != 0) {
		sprintf_s(info, MAX_PATH, "错误：方向计算失败");
		delete[] image1;
		delete[] tmpDirections;
		return -1;
	}

	//方向低通滤波
	float* directions = new float[iWidth * iHeight];
	if (DircLowPass(tmpDirections, directions, iWidth, iHeight) != 0) {
		sprintf_s(info, MAX_PATH, "错误：方向低通滤波失败");
		delete[] image1;
		delete[] tmpDirections;
		delete[] directions;
		return -1;
	}

	//保存结果数据(TXT 文件)
	if (SaveDataToTextFile(dstTxtFile, directions, iWidth, iHeight) != 0) {
		sprintf_s(info, MAX_PATH, "错误：保存结果数据失败");
		delete[] image1;
		delete[] tmpDirections;
		delete[] directions;
		return -1;
	}

	//保存结果图像(BMP 文件,仅用于显示)
	const int DIRECTION_SCALE = 100;//方向结果转换比例(仅用于结果显示)
	if (SaveDataToImageFile(srcImgFile, dstImgFile, directions, DIRECTION_SCALE) != 0) {
		sprintf_s(info, MAX_PATH, "错误：保存结果图像失败");
		delete[] image1;
		delete[] tmpDirections;
		delete[] directions;
		return -1;
	}

	//释放内存空间
	delete[] image1;
	delete[] tmpDirections;
	delete[] directions;

	//返回操作成败状态
	sprintf_s(info, MAX_PATH, "完成方向计算.");
	return 0;
}



void CFingerDlg::OnBnClickedBtnStep4()
{
	// 初始化操作结果信息
	char info[MAX_PATH] = { 0 };

	//指纹脊线方向计算
	Step4_Direction(info);

	//显示操作结果信息
	m_staticInfo.SetWindowTextW(ToWideChar(info));

	//显示图像
	ShowImageInCtrl(m_picCtrl1, STEP_IMG_3);//显示输入图像
	ShowImageInCtrl(m_picCtrl2, STEP_IMG_4);//显示输出图像
}



//---------------------------3.12---------------------------
//指纹脊线频率计算
//ucImg(源图数据),fDirection(脊线方向数据),fFrequency(脊线频率结果数据),iWidth(图像宽度),iHeight(图像高度)
int Frequency(unsigned char* ucImg, float* fDirection, float* fFrequency, int iWidth, int iHeight)
{

	//参数有效性检测(改进点）
	if (ucImg == NULL) {
		printf("错误：源图数据为空！\n");
		return -1;
	}
	if (fDirection == NULL) {
		printf("错误：脊线方向数据为空！\n");
		return -1;
	}
	if (fFrequency == NULL) {
		printf("错误：脊线频率结果数据为空！\n");
		return -1;
	}
	if (iWidth <= 0) {
		printf("错误：图像宽度无效（%d）！\n", iWidth);
		return -1;
	}
	if (iHeight <= 0) {
		printf("错误：图像高度无效（%d）！\n", iHeight);
		return -1;
	}

	//窗口大小
	const int SIZE_L = 32;
	const int SIZE_W = 16;
	const int SIZE_L2 = 16;
	const int SIZE_W2 = 8;

	//正弦波峰值点
	int peak_pos[SIZE_L];
	int peak_cnt;
	float peak_freq;
	float Xsig[SIZE_L];

	//方向
	float dir = 0.0;
	float cosdir = 0.0;
	float sindir = 0.0;
	float maxPeak, minPeak;

	//结果初始化
	float* frequency1 = new float[iWidth * iHeight];
	memset(fFrequency, 0, sizeof(float) * iWidth * iHeight);
	memset(frequency1, 0, sizeof(float) * iWidth * iHeight);

	int x, y;
	int d, k;
	int u, v;

	for (y = SIZE_L2; y < iHeight - SIZE_L2; y++)//逐行遍历(除去边缘区段)
	{
		for (x = SIZE_L2; x < iWidth - SIZE_L2; x++)//逐列遍历(除去边缘区段)
		{
			//当前像素的符号方向
			dir = fDirection[(y + SIZE_W2) * iWidth + (x + SIZE_W2)];
			cosdir = -sin(dir);
			sindir = cos(dir);

			//计算以当前像素为中心的 L*W 邻域窗口的幅值序列,X[0].X[-1]
			for (k = 0; k < SIZE_L; k++)
			{
				Xsig[k] = 0.0;
				for (d = 0; d < SIZE_W; d++)
				{
					u = (int)(x + (d - SIZE_W2) * cosdir + (k - SIZE_L2) * sindir);
					v = (int)(y + (d - SIZE_W2) * sindir - (k - SIZE_L2) * cosdir);
					//边界点处理
					if (u < 0)
					{
						u = 0;
					}
					else if (u > iWidth - 1)
					{
						u = iWidth - 1;
					}
					if (v < 0)
					{
						v = 0;
					}
					else if (v > iHeight - 1)
					{
						v = iHeight - 1;
					}
					Xsig[k] += ucImg[u + v * iWidth];
				}
				Xsig[k] /= SIZE_W;
			}

			//确定幅值序列变化范围
			maxPeak = minPeak = Xsig[0];
			for (k = 0; k < SIZE_L; k++)
			{
				if (minPeak > Xsig[k])
				{
					minPeak = Xsig[k];
				}
				if (maxPeak < Xsig[k])
				{
					maxPeak = Xsig[k];
				}
			}

			//确定峰值点位置
			peak_cnt = 0;
			if ((maxPeak - minPeak) > 64)
			{
				for (k = 0; k < SIZE_L; k++)
				{
					if ((Xsig[k - 1] < Xsig[k]) && (Xsig[k] >= Xsig[k + 1]))
					{
						peak_pos[peak_cnt++] = k;
					}
				}
			}

			//计算峰值点平均间距
			peak_freq = 0.0;
			if (peak_cnt >= 2)
			{
				for (k = 0; k < peak_cnt - 1; k++)
				{
					peak_freq += (peak_pos[k + 1] - peak_pos[k]);
				}
				peak_freq /= peak_cnt - 1;
			}

			//计算当前像素的频率
			if (peak_freq < 3.0 || peak_freq > 25.0)
			{
				frequency1[x + y * iWidth] = 0.0;
			}
			else
			{
				frequency1[x + y * iWidth] = 1.0 / peak_freq;
			}
		}
	}

	//对频率进行均值滤波
	for (y = SIZE_L2; y < iHeight - SIZE_L2; y++) //逐行遍历(除去边缘区段)
	{
		for (x = SIZE_L2; x < iWidth - SIZE_L2; x++) //逐列遍历(除去边缘区段)
		{
			k = x + y * iWidth;//当前像素位置(在频率数组中的数组下标)
			peak_freq = 0.0;
			//使用以当前像素为中心的5*5邻域窗口进行均值滤波
			for (v = -2; v <= 2; v++)
			{
				for (u = -2; u <= 2; u++)
				{
					peak_freq += frequency1[(x + u) + (y + v) * iWidth]; //求频率累加和
				}
			}
			fFrequency[k] = peak_freq / 25;//当前像素频率等于窗口内频率均值
		}
	}

	delete[] frequency1;

	return 0;
}

#define STEP_TXT_5 "temp\\Step5_Frequency.txt"
#define STEP_IMG_5 "temp\\Step5_Frequency.bmp"

//指纹脊线频率计算单步测试(改进后）
//参数:info(返回操作成功或失败提示信息)

int Step5_Frequency(char* info)
{
	//设置输入输出文件名
	char srcTxtFile_Img[MAX_PATH] = { STEP_TXT_3 };//图像源数据文件名
	char srcTxtFile_Dir[MAX_PATH] = { STEP_TXT_4 };//方向源数据文件名
	char srcImgFile[MAX_PATH] = { STEP_IMG_4 };//源图文件名
	char dstTxtFile[MAX_PATH] = { STEP_TXT_5 };//结果数据文件名
	char dstImgFile[MAX_PATH] = { STEP_IMG_5 };//结果图文件名

	//读取图像参数
	int iWidth, iHeight, iDepth;
	int flag = ReadBMPImgFilePara(srcImgFile, iWidth, iHeight, iDepth);
	if (flag != 0) {
		sprintf_s(info, MAX_PATH, "读取图像参数失败.");
		return -1;
	}

	//读取图像源数据
	unsigned char* image1 = new unsigned char[iWidth * iHeight];
	flag = ReadDataFromTextFile(srcTxtFile_Img, image1, iWidth, iHeight);
	if (flag != 0) {
		sprintf_s(info, MAX_PATH, "读取图像源数据失败.");
		delete[] image1;
		return -1;
	}
	//***************
	//读取方向源数据 - 修正部分(修改了这部分）
	unsigned char* direction_uchar = new unsigned char[iWidth * iHeight];
	flag = ReadDataFromTextFile(srcTxtFile_Dir, direction_uchar, iWidth, iHeight);
	if (flag != 0) {
		sprintf_s(info, MAX_PATH, "读取方向源数据失败.");
		delete[] image1;
		delete[] direction_uchar;
		return -1;
	}

	//将方向数据从unsigned char转换为float
	float* direction = new float[iWidth * iHeight];
	for (int i = 0; i < iWidth * iHeight; i++) {
		direction[i] = (float)direction_uchar[i]; // 或者根据实际的数据格式进行适当的转换
	}
	delete[] direction_uchar; // 释放临时的unsigned char数组
	//*******************
	//频率计算
	float* frequency = new float[iWidth * iHeight];
	flag = Frequency(image1, direction, frequency, iWidth, iHeight);
	if (flag != 0) {
		sprintf_s(info, MAX_PATH, "频率计算失败.");
		delete[] image1;
		delete[] direction;
		delete[] frequency;
		return -1;
	}

	//保存结果数据(TXT 文件)
	flag = SaveDataToTextFile(dstTxtFile, frequency, iWidth, iHeight);
	if (flag != 0) {
		sprintf_s(info, MAX_PATH, "保存结果数据失败.");
		delete[] image1;
		delete[] direction;
		delete[] frequency;
		return -1;
	}

	//保存结果图像(BMP 文件,仅用于显示)
	const int FREQUENCY_SCALE = 1000; //频率结果转换比例(仅用于结果显示)
	flag = SaveDataToImageFile(srcImgFile, dstImgFile, frequency, FREQUENCY_SCALE);
	if (flag != 0) {
		sprintf_s(info, MAX_PATH, "保存结果图像失败.");
		delete[] image1;
		delete[] direction;
		delete[] frequency;
		return -1;
	}

	//释放内存空间
	delete[] image1;
	delete[] direction;
	delete[] frequency;

	//返回操作成败状态
	sprintf_s(info, MAX_PATH, "完成频率计算.");
	return 0;
}



void CFingerDlg::OnBnClickedBtnStep5()
{
	// 初始化操作结果信息
	char info[MAX_PATH] = { 0 };

	//指纹脊线频率计算
	Step5_Frequency(info);

	//显示操作结果信息
	m_staticInfo.SetWindowText(ToWideChar(info));

	//显示图像
	ShowImageInCtrl(m_picCtrl1, STEP_IMG_4);//显示输入图像
	ShowImageInCtrl(m_picCtrl2, STEP_IMG_5);//显示输出图像
}


//--------------------------------3.13-------------------------

//指纹掩码计算
//ucmg(源图数据),fDirection(脊线方向数据),fFrequency(脊线频率数据),
//ucMask(掩码结果数据),iWidth(图像宽度),iHeight(图像高度)
int GetMask(unsigned char* ucImg, float* fDirection, float* fFrequency, unsigned char* ucMask, int iWidth, int iHeight)
{
	// 参数有效性检测(改进点）
	if (ucImg == NULL) {
		printf("错误：源图数据数组为空！\n");
		return -1;
	}
	if (fDirection == NULL) {
		printf("错误：脊线方向数据数组为空！\n");
		return -1;
	}
	if (fFrequency == NULL) {
		printf("错误：脊线频率数据数组为空！\n");
		return -1;
	}
	if (ucMask == NULL) {
		printf("错误：掩码结果数据数组为空！\n");
		return -1;
	}
	if (iWidth <= 0) {
		printf("错误：图像宽度无效（%d）！\n", iWidth);
		return -1;
	}
	if (iHeight <= 0) {
		printf("错误：图像高度无效（%d）！\n", iHeight);
		return -1;
	}
	//第1步:阈值分割(像素频率位于指定范围之内则设为前景点,否则设为背景点)
	float freqMin = 1.0 / 25.0;
	float freqMax = 1.0 / 3.0;
	int x, y, k;
	int pos, posout;

	memset(ucMask, 0, iWidth * iHeight); //结果初始化(全为背景点)

	for (y = 0; y < iHeight; y++) //逐行遍历
	{
		for (x = 0; x < iWidth; x++)//逐列遍历
		{
			pos = x + y * iWidth;
			posout = x + y * iWidth;
			ucMask[posout] = 0;
			if (fFrequency[pos] >= freqMin && fFrequency[pos] <= freqMax)
			{
				ucMask[posout] = 255;//频率位于指定范围之内则设为前景点
			}
		}
	}

	//第2步:填充孔洞(利用形态学的膨胀原理)
	for (k = 0; k < 4; k++)//重复膨胀多次(次数自定)
	{
		//标记前景点
		for (y = 1; y < iHeight - 1; y++)//逐行遍历
		{
			for (x = 1; x < iWidth - 1; x++)//逐列遍历
			{
				//前景点的上下左右四个相邻点都标记为前景点(将8位像素值的最高位设为1予以标记)
				if (ucMask[x + y * iWidth] == 0xFF)//前景点
				{
					ucMask[x - 1 + y * iWidth] |= 0x80;
					ucMask[x + 1 + y * iWidth] |= 0x80;
					ucMask[x + (y - 1) * iWidth] |= 0x80;
					ucMask[x + (y + 1) * iWidth] |= 0x80;
				}
			}
		}

		//判断和设置前景点
		for (y = 1; y < iHeight - 1; y++)//逐行遍历
		{
			for (x = 1; x < iWidth - 1; x++)//逐列遍历
			{
				//将标记为前景点的像素都设为前景点
				if (ucMask[x + y * iWidth])
				{
					ucMask[x + y * iWidth] = 0xFF;//设为前景点(像素值为255)
				}
			}
		}
	}

	//第3步:去除边缘和孤立点(利用形态学的腐蚀原理)
	for (k = 0; k < 12; k++)//重复腐蚀多次(次数自定)
	{
		//标记背景点
		for (y = 1; y < iHeight - 1; y++)//逐行遍历
		{
			for (x = 1; x < iWidth - 1; x++)//逐列遍历
			{
				//背景点的上下左右四个相邻点都标记为潜在背景点(将8位像素值的后7位都设为0予以标记)
				if (ucMask[x + y * iWidth] == 0x0)//背景点
				{
					ucMask[x - 1 + y * iWidth] &= 0x80;
					ucMask[x + 1 + y * iWidth] &= 0x80;
					ucMask[x + (y - 1) * iWidth] &= 0x80;
					ucMask[x + (y + 1) * iWidth] &= 0x80;
				}
			}
		}

		//判断和设置背景点
		for (y = 1; y < iHeight - 1; y++)//逐行遍历
		{
			for (x = 1; x < iWidth - 1; x++)//逐列遍历
			{
				//只要不是前景点的所有像素都设为背景点
				if (ucMask[x + y * iWidth] != 0xFF)//非前景点
				{
					ucMask[x + y * iWidth] = 0x0;//设为背景点(像素值为 0)
				}
			}
		}
	}

	return 0;
}
#define STEP_TXT_6 "temp\\Step6_Mask.txt"
#define STEP_IMG_6 "temp\\Step6_Mask.bmp"

//指纹掩码计算单步测试(改进点后）
//参数:info(返回操作成功或失败提示信息)
int Step6_Mask(char* info)
{
	//设置输入输出文件名
	char srcTxtFile_Img[MAX_PATH] = { STEP_TXT_3 }; //图像源数据文件名
	char srcTxtFile_Dir[MAX_PATH] = { STEP_TXT_4 }; //方向源数据文件名
	char srcTxtFile_Fre[MAX_PATH] = { STEP_TXT_5 }; //频率源数据文件名
	char srcImgFile[MAX_PATH] = { STEP_IMG_5 }; //源图文件名
	char dstTxtFile[MAX_PATH] = { STEP_TXT_6 }; //结果数据文件名
	char dstImgFile[MAX_PATH] = { STEP_IMG_6 }; //结果图文件名

	//读取图像参数
	int iWidth, iHeight, iDepth;
	int flag = ReadBMPImgFilePara(srcImgFile, iWidth, iHeight, iDepth);
	if (flag != 0) {
		sprintf_s(info, MAX_PATH, "读取图像参数失败.");
		return -1;
	}

	//读取图像源数据
	unsigned char* image1 = new unsigned char[iWidth * iHeight];
	flag = ReadDataFromTextFile(srcTxtFile_Img, image1, iWidth, iHeight);
	if (flag != 0) {
		sprintf_s(info, MAX_PATH, "读取图像源数据失败.");
		delete[] image1;
		return -1;
	}

	//读取方向源数据
	float* direction = new float[iWidth * iHeight];
	flag = ReadDataFromTextFile(srcTxtFile_Dir, direction, iWidth, iHeight);
	if (flag != 0) {
		sprintf_s(info, MAX_PATH, "读取方向源数据失败.");
		delete[] image1;
		delete[] direction;
		return -1;
	}

	//读取频率源数据
	float* frequency = new float[iWidth * iHeight];
	flag = ReadDataFromTextFile(srcTxtFile_Fre, frequency, iWidth, iHeight);
	if (flag != 0) {
		sprintf_s(info, MAX_PATH, "读取频率源数据失败.");
		delete[] image1;
		delete[] direction;
		delete[] frequency;
		return -1;
	}

	//掩码计算
	unsigned char* mask = new unsigned char[iWidth * iHeight];
	flag = GetMask(image1, direction, frequency, mask, iWidth, iHeight);
	if (flag != 0) {
		sprintf_s(info, MAX_PATH, "掩码计算失败.");
		delete[] image1;
		delete[] direction;
		delete[] frequency;
		delete[] mask;
		return -1;
	}

	//保存结果数据(TXT 文件)
	flag = SaveDataToTextFile(dstTxtFile, mask, iWidth, iHeight);
	if (flag != 0) {
		sprintf_s(info, MAX_PATH, "保存结果数据失败.");
		delete[] image1;
		delete[] direction;
		delete[] frequency;
		delete[] mask;
		return -1;
	}

	//保存结果图像(BMP 文件,仅用于显示)
	flag = SaveDataToImageFile(srcImgFile, dstImgFile, mask);
	if (flag != 0) {
		sprintf_s(info, MAX_PATH, "保存结果图像失败.");
		delete[] image1;
		delete[] direction;
		delete[] frequency;
		delete[] mask;
		return -1;
	}

	//释放空间
	delete[] image1;
	delete[] mask;
	delete[] direction;
	delete[] frequency;

	//返回操作成败状态
	sprintf_s(info, MAX_PATH, "完成掩码计算.");
	return 0;
}


void CFingerDlg::OnBnClickedBtnStep6()
{
	// 初始化操作结果信息
	char info[MAX_PATH] = { 0 };

	//指纹脊线频率计算
	Step6_Mask(info);

	//显示操作结果信息
	m_staticInfo.SetWindowText(ToWideChar(info));

	//显示图像
	ShowImageInCtrl(m_picCtrl1, STEP_IMG_5);//显示输入图像
	ShowImageInCtrl(m_picCtrl2, STEP_IMG_6);//显示输出图像
}



//------------------------------------------------3.14-----------------------------------------------
int GaborEnhance(unsigned char* ucImg, float* fDirection, float* fFrequency,
	unsigned char* ucMask, unsigned char* ucImgEnhanced,
	int iWidth, int iHeight)
{
	const float PI = 3.141592654f;
	int i, j, u, v;
	int wg2 = 5;
	float sum, f, g;
	float x2, y2;
	float dx2 = 1.0f / (4.0f * 4.0f);
	float dy2 = 1.0f / (4.0f * 4.0f);

	memset(ucImgEnhanced, 0, iWidth * iHeight);

	for (j = wg2; j < iHeight - wg2; j++)
	{
		for (i = wg2; i < iWidth - wg2; i++)
		{
			if (ucMask[j * iWidth + i] == 0)
				continue;

			g = fDirection[j * iWidth + i];
			f = fFrequency[j * iWidth + i];
			g += PI / 2.0f;

			sum = 0.0f;
			for (v = -wg2; v <= wg2; v++)
			{
				for (u = -wg2; u <= wg2; u++)
				{
					x2 = -u * sin(g) + v * cos(g);
					y2 = u * cos(g) + v * sin(g);
					sum += exp(-0.5f * (x2 * x2 * dx2 + y2 * y2 * dy2)) * cos(2 * PI * x2 * f)
						* ucImg[(i - u) + (j - v) * iWidth];
				}
			}

			if (sum > 255.0f)
				sum = 255.0f;
			if (sum < 0.0f)
				sum = 0.0f;

			ucImgEnhanced[i + j * iWidth] = (unsigned char)sum;
		}
	}

	return 0;
}

#define STEP_TXT_7 "temp\\ Step7_GaborEnhance.txt"
#define STEP_IMG_7 "temp\\ Step7_GaborEnhance.bmp"
int Step7_GaborEnhance(char* info)
{
	char srcTxtFile_Img[MAX_PATH] = { STEP_TXT_3 };
	char srcTxtFile_Dir[MAX_PATH] = { STEP_TXT_4 };
	char srcTxtFile_Fre[MAX_PATH] = { STEP_TXT_5 };
	char srcTxtFile_Msk[MAX_PATH] = { STEP_TXT_6 };
	char srcImgFile[MAX_PATH] = { STEP_IMG_6 };
	char dstTxtFile[MAX_PATH] = { STEP_TXT_7 };
	char dstImgFile[MAX_PATH] = { STEP_IMG_7 };

	int iWidth, iHeight, iDepth;
	ReadBMPImgFilePara(srcImgFile, iWidth, iHeight, iDepth);

	unsigned char* image1 = new unsigned char[iWidth * iHeight];
	ReadDataFromTextFile(srcTxtFile_Img, image1, iWidth, iHeight);

	float* direction = new float[iWidth * iHeight];
	ReadDataFromTextFile(srcTxtFile_Dir, direction, iWidth, iHeight);

	float* frequency = new float[iWidth * iHeight];
	ReadDataFromTextFile(srcTxtFile_Fre, frequency, iWidth, iHeight);

	unsigned char* mask = new unsigned char[iWidth * iHeight];
	ReadDataFromTextFile(srcTxtFile_Msk, mask, iWidth, iHeight);

	unsigned char* image2 = new unsigned char[iWidth * iHeight];
	GaborEnhance(image1, direction, frequency, mask, image2, iWidth, iHeight);

	SaveDataToTextFile(dstTxtFile, image2, iWidth, iHeight);
	SaveDataToImageFile(srcImgFile, dstImgFile, image2);

	delete[] image1;
	delete[] direction;
	delete[] frequency;
	delete[] mask;
	delete[] image2;

	sprintf_s(info, MAX_PATH, "完成Gabor滤波增强.");
	return 0;
}

void CFingerDlg::OnBnClickedBtnStep7()
{// 初始化操作结果信息
	char info[MAX_PATH] = { 0 };

	//Gabor滤波增强
	Step7_GaborEnhance(info);

	//显示操作结果信息
	m_staticInfo.SetWindowTextW(ToWideChar(info));

	//显示图像
	ShowImageInCtrl(m_picCtrl1, STEP_IMG_6);//显示输入图像
	ShowImageInCtrl(m_picCtrl2, STEP_IMG_7);//显示输出图像
}


//--------------------  3.16  ----------------------------
//图像二值化
//ucImage(源图数据)，ucBinImage(结果图数据)，iWidth(图像宽度)，iHeight(图像高度)，uThreshold(二值化灰度阈值)
int BinaryImg(unsigned char* ucImage, unsigned char* ucBinImage, int iWidth, int iHeight, unsigned char uThreshold)
{
	//分别定义指向源图数据和结果图数据的数据指针
	unsigned char* pStar = ucImage, * pEnd = ucImage + iWidth * iHeight;
	unsigned char* pDest = ucBinImage;
	//逐一遍历所有像素
	while (pStar < pEnd)
	{
		*pDest = *pStar > uThreshold ? 1 : 0;//二值化
		pStar++;//源图数据指针后移
		pDest++;//结果图数据指针后移
	}
	return 0;
}

int BinaryToGray(unsigned char* ucBinImg, unsigned char* ucGrayImg, int iWidth, int iHeight)
{
	unsigned char* pStart = ucBinImg, * pEnd = ucBinImg + iWidth * iHeight;
	unsigned char* pDest = ucGrayImg;

	while (pStart < pEnd) 
	{
		*pDest = (*pStart) > 0 ? 255 : 0;
		pStart++;
		pDest++;
	}
	return 0;
}

#define STEP_TXT_8 "temp\\Step8_Binary.txt"
#define STEP_IMG_8 "temp\\Step8_Bonary.bmp"
int Step8_Binary(char* info)
{
	char srcTxtFile[MAX_PATH] = { STEP_TXT_7 };
	char srcImgFile[MAX_PATH] = { STEP_IMG_7 };
	char dstTxtFile[MAX_PATH] = { STEP_TXT_8 };
	char dstImgFile[MAX_PATH] = { STEP_IMG_8 };

	int iWidth, iHeight, iDepth;
	ReadBMPImgFilePara(srcImgFile, iWidth, iHeight, iDepth);

	unsigned char* image1 = new unsigned char[iWidth * iHeight];
	ReadDataFromTextFile(srcTxtFile, image1, iWidth, iHeight);

	unsigned char* image2 = new unsigned char[iWidth * iHeight];
	BinaryImg(image1,image2, iWidth, iHeight,128);
	SaveDataToTextFile(dstTxtFile, image2, iWidth, iHeight);

	BinaryToGray(image2, image1, iWidth, iHeight);
	SaveDataToImageFile(srcImgFile, dstImgFile, image1);

	delete[] image1;
	delete[] image2;

	sprintf_s(info, MAX_PATH, "完成二值化");
	return 0;
}

void CFingerDlg::OnBnClickedBtnStep8()
{
	char info[MAX_PATH] = { 0 };
	Step8_Binary(info);

	m_staticInfo.SetWindowTextW(ToWideChar(info));

	ShowImageInCtrl(m_picCtrl1, STEP_IMG_7);
	ShowImageInCtrl(m_picCtrl2, STEP_IMG_8);
}








//------------------------------------------------3.17-----------------------------------------------
int Thinning(unsigned char* ucBinedImg, unsigned char* ucThinnedImage, int iWidth, int iHeight, int ilterativeLimit)
{
	//定义变量
	unsigned char x1, x2, x3, x4, x5, x6, x7, x8, xp;
	unsigned char g1, g2, g3, g4;
	unsigned char b1, b2, b3, b4;
	unsigned char np1, np2, npm;
	unsigned char* pUp, * pDown, * pImg;
	int iDeletedPoints = 0;
	//结果初始化
	memcpy(ucThinnedImage, ucBinedImg, iWidth * iHeight);
	for (int it = 0; it < ilterativeLimit; it++)//重复执行,一直到无点可删为止
	{
		iDeletedPoints = 0;//初始化本次迭代所删点数
		//本次迭代内第1次遍历(使用条件G1&G2&G3)
		for (int i = 1; i < iHeight - 1; i++)//逐行遍历
		{
			//初始化邻域指针
			pUp = ucBinedImg + (i - 1) * iWidth;
			pImg = ucBinedImg + i * iWidth;
			pDown = ucBinedImg + (i + 1) * iWidth;

			for (int j = 1; j < iWidth - 1; j++)//逐列遍历
			{
				//调整邻域指针
				pUp++;
				pImg++;//当前像素(窗口中心像素) 
				pDown++;

				//跳过背景点(背景点像素值为0) 
				if (!*pImg)
					continue;

				//获取 3*3邻域窗口内所有9个像素的灰度值 
				x6 = *(pUp - 1);
				x5 = *(pImg - 1);
				x4 = *(pDown - 1);

				x7 = *pUp;
				xp = *pImg;
				x3 = *pDown;

				x8 = *(pUp + 1);
				x1 = *(pImg + 1);
				x2 = *(pDown + 1);

				//判断条件 G1
				b1 = !x1 && (x2 == 1 || x3 == 1);
				b2 = !x3 && (x4 == 1 || x5 == 1);
				b3 = !x5 && (x6 == 1 || x7 == 1);
				b4 = !x7 && (x8 == 1 || x1 == 1);

				g1 = (b1 + b2 + b3 + b4) == 1;

				//判断条件G2 
				np1 = x1 || x2;
				np1 += x3 || x4;
				np1 += x5 || x6;
				np1 += x7 || x8;
				np2 = x2 || x3;
				np2 += x4 || x5;
				np2 += x6 || x7;
				np2 += x8 || x1;

				npm = np1 > np2 ? np2 : np1;
				g2 = npm >= 2 && npm <= 3;

				//判断条件G3和G4
				g3 = (x1 && (x2 || x3 || !x8)) == 0;
				g4 = (x5 && (x6 || x7 || !x4)) == 0;
				//组合判断(使用条件G1&G2&G3) 
				if (g1 && g2 && g3)
				{
					ucThinnedImage[iWidth * i + j] = 0;//删掉当前像素(置为背景点)
					++iDeletedPoints;//本次迭代所删点数加1
				}

			}//end for(j)列
		}//end for (i)行

		//结果同步
		memcpy(ucBinedImg, ucThinnedImage, iWidth * iHeight);

		//本次迭代内第2次遍历(使用条件G1&G2&G4) 
		for (int i = 1; i < iHeight - 1; i++)//逐行遍历
		{
			//初始化邻域指针
			pUp = ucBinedImg + (i - 1) * iWidth;
			pImg = ucBinedImg + i * iWidth;
			pDown = ucBinedImg + (i + 1) * iWidth;

			for (int j = 1; j < iWidth - 1; j++)//逐列遍历
			{
				//调整邻域指针 
				pUp++;
				pImg++;//当前像素(窗口中心像素) 
				pDown++;//跳过背景点(背景点像素值为0) 
				if (!*pImg)
					continue;

				//获取 3*3邻域窗口内所有9个像素的灰度值 
				x6 = *(pUp - 1);
				x5 = *(pImg - 1);
				x4 = *(pDown - 1);
				x7 = *pUp; xp = *pImg;
				x3 = *pDown;
				x8 = *(pUp + 1);
				x1 = *(pImg + 1);
				x2 = *(pDown + 1);

				//判断条件 G1
				b1 = !x1 && (x2 == 1 || x3 == 1);
				b2 = !x3 && (x4 == 1 || x5 == 1);
				b3 = !x5 && (x6 == 1 || x7 == 1);
				b4 = !x7 && (x8 == 1 || x1 == 1);

				g1 = (b1 + b2 + b3 + b4) == 1;

				//判断条件G2 
				np1 = x1 || x2;
				np1 += x3 || x4;
				np1 + -x5 || x6;
				np1 + -x7 || x8;
				np2 = x2 || x3;
				np2 += x4 || x5;
				np2 += x6 || x7;
				np2 += x8 || x1;

				npm = np1 > np2 ? np2 : np1;
				g2 = npm >= 2 && npm <= 3;

				//判断条件G3和G4
				g3 = (x1 && (x2 || x3 || !x8)) == 0;
				g4 = (x5 && (x6 || x7 || !x4)) == 0;

				//组合判断(使用条件G1&G2&G4)
				if (g1 && g2 && g4)
				{
					ucThinnedImage[iWidth * i + j] = 0;//删掉当前像素(置为背景点)
					++iDeletedPoints;//本次迭代所删点数加1
				}
			}//end for (j) 列
		}//end for (i) 行
		//结果同步
		memcpy(ucBinedImg, ucThinnedImage, iWidth * iHeight);

		//如果本次迭代已无点可删,则停止迭代 
		if (iDeletedPoints == 0)
			break;
	}
	//清除边缘区段
	for (int i = 0; i < iHeight; i++)
	{
		for (int j = 0; j < iWidth; j++)
		{
			if (i < 16)//上边缘
				ucThinnedImage[i * iWidth + j] = 0;

			else if (i >= iHeight - 16)//下边缘
				ucThinnedImage[i * iWidth + j] = 0;

			else if (j < 16)//左边缘
				ucThinnedImage[i * iWidth + j] = 0;

			else if (j >= iWidth - 16)//右边缘
				ucThinnedImage[i * iWidth + j] = 0;
		}
	}
	return 0;
}

#define STEP_TXT_9 "temp\\Step9_Thinning.txt"
#define STEP_IMG_9 "temp\\Step9_Thinning.bmp"
// 细化单步测试
// 参数: info (返回操作成功或失败提示信息)
int Step9_Thinning(char* info)
{
	// 设置输入输出文件名
	char srcTxtFile[MAX_PATH] = { STEP_TXT_8 };  // 源数据文件名
	char srcImgFile[MAX_PATH] = { STEP_IMG_8 };  // 源图像文件名
	char dstTxtFile[MAX_PATH] = { STEP_TXT_9 };  // 结果数据文件名
	char dstImgFile[MAX_PATH] = { STEP_IMG_9 };  // 结果图像文件名

	// 获取图像参数
	int iWidth, iHeight, iDepth;
	if (ReadBMPImgFilePara(srcImgFile, iWidth, iHeight, iDepth) != 0) {
		sprintf_s(info, MAX_PATH, "读取图像参数失败.");
		return -1;
	}

	// 获取源数据
	unsigned char* image1 = new unsigned char[iWidth * iHeight];
	if (ReadDataFromTextFile(srcTxtFile, image1, iWidth, iHeight) != 0) {
		sprintf_s(info, MAX_PATH, "读取源数据失败.");
		delete[] image1;
		return -1;
	}

	// 细化处理
	unsigned char* image2 = new unsigned char[iWidth * iHeight];
	if (Thinning(image1, image2, iWidth, iHeight, 200) != 0) {
		sprintf_s(info, MAX_PATH, "细化处理失败.");
		delete[] image1;
		delete[] image2;
		return -1;
	}

	// 保存结果数据(TXT文件)
	if (SaveDataToTextFile(dstTxtFile, image2, iWidth, iHeight) != 0) {
		sprintf_s(info, MAX_PATH, "保存结果数据失败.");
		delete[] image1;
		delete[] image2;
		return -1;
	}

	// 二值图显示转换
	if (BinaryToGray(image2, image1, iWidth, iHeight) != 0) {
		sprintf_s(info, MAX_PATH, "二值图转换失败.");
		delete[] image1;
		delete[] image2;
		return -1;
	}

	// 保存结果图像(BMP文件，仅用于显示)
	if (SaveDataToImageFile(srcImgFile, dstImgFile, image1) != 0) {
		sprintf_s(info, MAX_PATH, "保存结果图像失败.");
		delete[] image1;
		delete[] image2;
		return -1;
	}

	// 释放内存空间
	delete[] image1;
	delete[] image2;

	// 返回操作成功状态
	sprintf_s(info, MAX_PATH, "完成细化.");
	return 0;
}

void CFingerDlg::OnBnClickedBtnStep9()
{
	char info[MAX_PATH] = { 0 };

	//Gabor滤波增强
	Step9_Thinning(info);

	//显示操作结果信息
	m_staticInfo.SetWindowTextW(ToWideChar(info));

	//显示图像
	ShowImageInCtrl(m_picCtrl1, STEP_IMG_8);//显示输入图像
	ShowImageInCtrl(m_picCtrl2, STEP_IMG_9);//显示输出图像
}



//-------------------------------- 3.18 --------------------------------------
//指纹特征提取
//ucThinImg(源图数据), ucMinulmg(结果图数据), iWidth(图像宽度), iHeight(图像高度)
int Extract(unsigned char* ucThinImg, unsigned char* ucMinulmg, int iWidth, int iHeight)
{
	//定义变量
	unsigned char* pDest = ucMinulmg; //结果图数据指针
	unsigned char* pUp, * pDown, * pImg;//源图邻域指针
	unsigned char x1, x2, x3, x4, x5, x6, x7, x8;//八邻点
	unsigned char nc;//八邻点中黑点数量
	int iMinuCount = 0;//特征点数量

	//结果初始化(全设为 0, 表示都是非特征点)
	memset(pDest, 0, iWidth * iHeight);

	//遍历源图以提取指纹特征
	for (int i = 1; i < iHeight - 1; i++)//逐行遍历
	{
		//初始化邻域指针
		pUp = ucThinImg + (i - 1) * iWidth;
		pImg = ucThinImg + i * iWidth;
		pDown = ucThinImg + (i + 1) * iWidth;

		for (int j = 1; j < iWidth - 1; j++)//逐列遍历
		{
			//调整邻域指针
			pUp++;
			pImg++;
			pDown++;

			//跳过背景点(背景点像素值为 0)
			if (!*pImg)
			{
				continue;
			}

			//获取 3*3 邻域窗口内所有 8 个邻点像素的灰度值
			x6 = *(pUp - 1);
			x5 = *(pImg - 1);
			x4 = *(pDown - 1);

			x7 = *pUp;
			x3 = *pDown;

			x8 = *(pUp + 1);
			x1 = *(pImg + 1);
			x2 = *(pDown + 1);

			//统计八邻点中黑点数量
			nc = x1 + x2 + x3 + x4 + x5 + x6 + x7 + x8;

			//特征点判断
			if (nc == 1) //端点
			{
				pDest[i * iWidth + j] = 1; //结果图中对应像素点设为 1(表示端点)
				++iMinuCount;//特征点数量加 1
			}
			else if (nc == 3)//分叉点
			{
				pDest[1 * iWidth + j] = 3;//结果图中对应像素点设为 3(表示分叉点)
				++iMinuCount;//特征点数量加 1
			}
		}
	}
	return iMinuCount; //返回特征点数量
}

#define STEP_TXT_10 "temp\Step10_MinuExtract.txt"
#define STEP_IMG_10 "temp\Step10_MinuExtract.bmp"
//特征提取单步测试
//参数:minuCount(返回特征点数量),info(返回操作成功或失败提示信息)
int Step10_MinuExtract(int& minuCount, char* info)
{
	//结果初始化
	minuCount = 0;
	//设置输入输出文件名
	char srcTxtFile[MAX_PATH] = { STEP_TXT_9 };//源数据文件名
	char srcImgFile[MAX_PATH] = { STEP_IMG_9 };//源图文件名
	char dstTxtFile[MAX_PATH] = { STEP_TXT_10 };//结果数据文件名
	char dstImgFile[MAX_PATH] = { STEP_IMG_10 };//结果图文件名

	//读取图像参数
	int iWidth, iHeight, iDepth;
	ReadBMPImgFilePara(srcImgFile, iWidth, iHeight, iDepth);

	//读取源数据
	unsigned char* image1 = new unsigned char[iWidth * iHeight];
	ReadDataFromTextFile(srcTxtFile, image1, iWidth, iHeight);

	//特征提取
	unsigned char* image2 = new unsigned char[iWidth * iHeight];
	minuCount = Extract(image1, image2, iWidth, iHeight);

	//保存结果数据(TXT 文件)
	SaveDataToTextFile(dstTxtFile, image2, iWidth, iHeight);

	//保存结果图像(BMP 文件,仅用于显示)
	BinaryToGray(image2, image1, iWidth, iHeight); //二值图显示转换
	SaveDataToImageFile(srcImgFile, dstImgFile, image1);

	//释放内存空间

	delete[] image1;
	delete[] image2;

	//返回成败状态

	sprintf_s(info, MAX_PATH, "完成特征提取");

	return 0;
}


void CFingerDlg::OnBnClickedBtnStep10()
{
	char info[MAX_PATH] = { 0 };

	//Gabor滤波增强
	Step10_MinuExtract(m_minuCount,info);

	//显示操作结果信息
	m_staticInfo.SetWindowTextW(ToWideChar(info));

	//显示图像
	ShowImageInCtrl(m_picCtrl1, STEP_IMG_9);//显示输入图像
	ShowImageInCtrl(m_picCtrl2, STEP_IMG_10);//显示输出图像
}




//-------------------------- 3.19 ---------------------------
//特征过滤
//minuData(特征图数据),thinData(细化图数据),minutiaes(特征点数组),minuCount(特征点数量), iWidth(图像宽度), Height(图像高度)

struct NEIGHBOR
{
	int x; //横坐标(列坐标)
	int y; //纵坐标(行坐标)  // 修复：将俄语字符'y'改为英文字符'y'
	int type; //特征点类型(1-端点,3-分叉点)
	float Theta; //两点连线角度(弧度)
	float Theta2Ridge; //两点脊线方向夹角(弧度)
	float ThetaThisNibor; //相邻特征点的脊线方向(弧度)
	int distance; //两点距离(像素数量)
};

//特征点结构
struct MINUTIAE
{
	int x; //横坐标(列坐标)
	int y; //纵坐标(行坐标)
	int type; //特征点类型(1-端点,3-分叉点)
	float theta; //该点处的脊线方向(弧度)
	NEIGHBOR* neibors; //相邻特征点序列
};


//去除边缘特征点
//minutiaes(特征点数组),count(特征点数量),ucImg(源图数据),iWidth(图像宽度), iHeight(图像高度)
int CutEdge(MINUTIAE* minutiaes, int count, unsigned char* ucImg, int iWidth, int iHeight)
{
	//定义变量
	int minuCount = count;
	int x, y, type;
	bool del;
	//初始化标记数组
	int* pFlag = new int[minuCount]; //标记数组(标记值:0-保留,1-删除)
	memset(pFlag, 0, sizeof(int) * minuCount); //初始化(全0全保留)
	//遍历所有特征点
	for (int i = 0; i < minuCount; i++)
	{
		//获取当前特征点信息
		y = minutiaes[i].y - 1;//纵坐标(行坐标)
		x = minutiaes[i].x - 1;//横坐标(列坐标)
		type = minutiaes[i].type;//特征点类型(1-端点,3-分叉点)
		//将当前特征点的删除标记初始化为 true
		del = true;
		//根据当前特征点的位置判断其是否边缘特征点
		if (x < iWidth / 2)//如果位于图像左半图
		{
			if (abs(iWidth / 2 - x) > abs(iHeight / 2 - y))//如果位于图像左半图的左侧
			{
				//在特征图中查找当前特征点同一行左侧是否还有其他特征点
				while (--x >= 0)
				{
					//修复：正确的数组索引计算
					if (ucImg[x + y * iWidth] > 0)
					{
						del = false;
						break;
					}
				}
			}
			else
			{
				if (y > iHeight / 2)//如果位于图像左半图的右下侧
				{
					//在特征图中查找当前特征点同一列下侧是否还有其他特征点
					while (++y < iHeight)//逐一下移查找
					{
						//修复：正确的数组索引计算
						if (ucImg[x + y * iWidth] > 0)
						{
							del = false;//删除标记置为 false
							break;//停止当前特征点的下移查找过程
						}
					}
				}
				else
				{
					//在特征图中查找当前特征点同一列上侧是否还有其他特征点
					while (--y >= 0)//逐一上移查找
					{
						//修复：正确的数组索引计算
						if (ucImg[x + y * iWidth] > 0)
						{
							del = false;
							break;
						}
					}
				}
			}
		}
		else
		{
			if (abs(iWidth / 2 - x) > abs(iHeight / 2 - y))//如果位于图像右半图的右侧
			{
				//在特征图中查找当前特征点同一行右侧是否还有其他特征点
				while (++x < iWidth)//逐一右移查找
				{
					//修复：正确的数组索引计算
					if (ucImg[x + y * iWidth] > 0)
					{
						del = false;
						break;
					}
				}
			}
			else
			{
				if (y > iHeight / 2)//如果位于图像右半图的左下侧
				{
					//在特征图中查找当前特征点同一列下侧是否还有其他特征点
					while (++y < iHeight)//逐一下移查找
					{
						//修复：正确的数组索引计算
						if (ucImg[x + y * iWidth] > 0)
						{
							del = false;//删除标记置为 false
							break;//停止当前特征点的下移查找过程
						}
					}
				}
				else
				{
					//在特征图中查找当前特征点同一列上侧是否还有其他特征点
					while (--y >= 0)//逐一上移查找
					{
						//修复：正确的数组索引计算
						if (ucImg[x + y * iWidth] > 0)
						{
							del = false;
							break;
						}
					}
				}
			}
		}
		if (del)//如果当前特征点的删除标记为true,则表明其为边缘特征点,应予以删除
		{
			pFlag[i] = 1;//在标记数组中将其标记设置为1(表示删除)
			continue;//继续判断结构数组中的下一个特征点
		}
	}
	//重组特征点结构数组(在当前结构数组中将所有有效特征点前移)
	int newCount = 0;//有效特征点数量(同时也是重组后的有效特征点数组下标)
	for (int i = 0; i < minuCount; i++)
	{
		if (pFlag[i] == 0)//如果当前特征点需要保留(标记值:0-保留,1-删除)
		{
			memcpy(&minutiaes[newCount], &minutiaes[i], sizeof(MINUTIAE));//特征点结构整体复制
			newCount++; //有效特征点下标后移(有效特征点数量加1)
		}
	}
	delete[] pFlag;
	pFlag = NULL;
	//返回有效特征点数量
	return newCount;
}

int MinuFilter(unsigned char* minuData, unsigned char* thinData, MINUTIAE* minutiaes, int& minuCount, int iWidth, int iHeight)
{
	//第1步:计算细化图中各点方向
	float* dir = new float[iWidth * iHeight];
	memset(dir, 0, iWidth * iHeight * sizeof(float));
	ImgDirection(thinData, dir, iWidth, iHeight);//计算脊线方向
	//第2步:从特征图中提取特征点数据
	unsigned char* pImg;
	unsigned char val;
	int temp = 0;
	for (int i = 1; i < iHeight - 1; i++)//逐行遍历
	{
		pImg = minuData + i * iWidth;
		for (int j = 1; j < iWidth - 1; j++)//逐列遍历
		{
			//获取特征图数据
			++pImg;//特征图指针后移
			val = *pImg;//特征图像素值(0-非特征点,1-端点,3-分叉点)
			//提取特征点数据
			if (val > 0)
			{
				minutiaes[temp].x = j + 1;//横坐标(从1开始)
				minutiaes[temp].y = i + 1;//纵坐标(从1开始)
				minutiaes[temp].theta = dir[i * iWidth + j];//脊线方向
				minutiaes[temp].type = int(val);//特征点类型(1-端点,3-分叉点)
				++temp;//特征点数组指针后移
			}
		}
	}
	delete[] dir;
	//第3步:去除边缘特征点
	minuCount = CutEdge(minutiaes, minuCount, thinData, iWidth, iHeight);
	//第4步:去除毛刺/小孔/间断等伪特征点
	//初始化标记数组
	int* pFlag = new int[minuCount];//标记数组(标记值:0-保留,1-删除)
	memset(pFlag, 0, sizeof(int) * minuCount);
	//遍历所有特征点
	int x1, x2, y1, y2, type1, type2;
	for (int i = 0; i < minuCount; i++)//特征点1遍历
	{
		//获取特征点1的信息
		x1 = minutiaes[i].x;
		y1 = minutiaes[i].y;
		type1 = minutiaes[i].type; //特征点类型(1-端点,3-分叉点)
		for (int j = i + 1; j < minuCount; j++)//特征点2遍历
		{
			//跳过已删特征点
			if (pFlag[j] == 1)
			{
				continue;
			}
			//获取特征点2的信息
			x2 = minutiaes[j].x;
			y2 = minutiaes[j].y;
			type2 = minutiaes[j].type; //特征点类型(1-端点,3-分叉点)
			//计算两点间距
			int r = (int)sqrt(float((y1 - y2) * (y1 - y2) + (x1 - x2) * (x1 - x2)));
			//删除间距过小的特征点
			if (r <= 4)//如果间距不大于4则认为间距过小(间距阈值可自定)
			{
				if (type1 == type2)//如果两点类型相同
				{
					if (type1 == 1)//如果两点都是端点,则认定为"短线或纹线间断"
					{
						pFlag[i] = pFlag[j] = 1;//同时删掉两点
					}
					else//如果两点都是分叉点,则认定为"小孔"
					{
						pFlag[j] = 1;//只删掉点2
					}
				}
				else if (type1 == 1)//如果点1是端点而点2是分叉点,则点1为"毛刺
				{
					pFlag[i] = 1;//只删掉点1
				}
				else
				{
					pFlag[j] = 1;
				}
			}
		}
	}
	//重组特征点结构数组(在当前结构数组中将所有有效特征点前移)
	int newCount = 0;//有效特征点数量(同时也是重组后的有效特征点数组下标)
	for (int i = 0; i < minuCount; i++)
	{
		if (pFlag[i] == 0)//如果当前特征点需要保留(标记值:0-保留,1-删除)
		{
			memcpy(&minutiaes[newCount], &minutiaes[i], sizeof(MINUTIAE));//特征点结构整体复制
			newCount++; //有效特征点下标后移(有效特征点数量加1)
		}
	}
	delete[] pFlag;
	minuCount = newCount;//保存有效特征点数量

	//返回结果
	return 0;
}


#define STEP_TXT_11 "temp\\Step11_MinuFilter.txt"
#define STEP_IMG_11 "temp\\Step11_MinuFilter.bmp"

//特征提取单步测试
//参数:minuCount(返回特征点数量),info(返回操作成功或失败提示信息)
int Step11_MinuFilter(int& minuCount, char* info)
{
	const int MINU_COUNT_THRED = 4;
	if (minuCount < MINU_COUNT_THRED)
	{
		sprintf_s(info, MAX_PATH, "输入参数无效.");
		return -1;
	}
	//结果初始化
	//设置输入输出文件名
	char srcTxtFile_Minu[MAX_PATH] = { STEP_TXT_10 };//特征图源数据文件名
	char srcTxtFile_Thin[MAX_PATH] = { STEP_TXT_9 };//细化图源数据文件名
	char srcImgFile[MAX_PATH] = { STEP_IMG_10 };//源图文件名
	char dstTxtFile[MAX_PATH] = { STEP_TXT_11 };//结果数据文件名
	char dstImgFile[MAX_PATH] = { STEP_IMG_11 };//结果图文件名

	//读取图像参数
	int iWidth, iHeight, iDepth;
	ReadBMPImgFilePara(srcImgFile, iWidth, iHeight, iDepth);

	//读取源数据
	unsigned char* image1 = new unsigned char[iWidth * iHeight];
	ReadDataFromTextFile(srcTxtFile_Minu, image1, iWidth, iHeight);

	unsigned char* thin = new unsigned char[iWidth * iHeight];
	ReadDataFromTextFile(srcTxtFile_Thin, thin, iWidth, iHeight);

	///特征过滤
	MINUTIAE* minutiaes = new MINUTIAE[minuCount];
	// 修复：正确的memset用法
	memset(minutiaes, 0, sizeof(MINUTIAE) * minuCount);

	// 修复：明确调用全局函数
	::MinuFilter(image1, thin, minutiaes, minuCount, iWidth, iHeight);

	//生成结果图像
	unsigned char* image2 = new unsigned char[iWidth * iHeight];
	memset(image2, 0, iWidth * iHeight);
	for (int i = 0; i < minuCount; i++)
	{
		image2[(minutiaes[i].y - 1) * iWidth + (minutiaes[i].x - 1)] = 0xff;
	}
	//保存结果数据(TXT 文件)
	SaveDataToTextFile(dstTxtFile, image2, iWidth, iHeight);

	//保存结果图像(BMP 文件,仅用于显示)
	SaveDataToImageFile(srcImgFile, dstImgFile, image2);

	//释放空间
	delete[] image1;
	delete[] thin;
	delete[] minutiaes;
	delete[] image2;
	//返回操作成败状态
	sprintf_s(info, MAX_PATH, "完成特征过滤.");
	return 0;
}

void CFingerDlg::OnBnClickedBtnStep11()
{
	//初始化操作结果信息
	char info[MAX_PATH] = { 0 };
	//特征过滤
	Step11_MinuFilter(m_minuCount, info);
	//显示操作结果信息
	m_staticInfo.SetWindowText(ToWideChar(info));
	//显示图像
	ShowImageInCtrl(m_picCtrl1, STEP_IMG_10);//显示输入图像
	ShowImageInCtrl(m_picCtrl2, STEP_IMG_11);//显示输出图像
}



//------------------------ 3.20 --------------------
//保存特征模板文件
//minutiaes(特征点数组),count(特征点数量),fileName(模板文件名)
int SaveMinutiae(MINUTIAE* minutiaes, int count, char* fileName)
{
	//打开文件(二进制写入方式)
	FILE* fp = fopen(fileName, "wb");
	if (!fp)
	{
		return -1;
	}
	//将所有特征点的结构体数据整体写入文件
	const static int TemplateFileFlag = 0x3571027f;
	fwrite(&TemplateFileFlag, sizeof(int), 1, fp);//写入特征模板文件标记
	fwrite(&count, sizeof(int), 1, fp); //写入特征点数量
	for (int i = 0; i < count; i++)//逐一写入所有特征点
	{
		fwrite(&(minutiaes[i]), sizeof(MINUTIAE), 1, fp);//将特征点结构整体写入
	}
	fclose(fp);
	return 0;
}
#define STEP_TXT_11 "temp\\Step11_MinuFilter.txt"
#define STEP_IMG_11 "temp\\Step11_MinuFilter.bmp"
#define STEP_IMG_11_MDL "temp\\Step11_MinuFilter_MDL.mdl"
//特征过滤单步测试
//参数:minuCount(特征点数量), info(返回操作成功或失败提示信息)
int Step11_MinuFilter_NEW(int& minuCount, char* info)
{
	//设置输入输出文件名
	char srcTxtFile_Minu[MAX_PATH] = { STEP_TXT_10 };//特征图源数据文件名
	char srcTxtFile_Thin[MAX_PATH] = { STEP_TXT_9 };//细化图源数据文件名
	char srcImgFile[MAX_PATH] = { STEP_IMG_10 };//源图文件名
	char dstTxtFile[MAX_PATH] = { STEP_TXT_11 };//结果数据文件名
	char dstImgFile[MAX_PATH] = { STEP_IMG_11 };//结果图文件名
	char dstMdlFile[MAX_PATH] = { STEP_IMG_11_MDL };//结果模板文件名


	//读取图像参数
	int iWidth, iHeight, iDepth;
	ReadBMPImgFilePara(srcImgFile, iWidth, iHeight, iDepth);

	//读取源数据
	unsigned char* image1 = new unsigned char[iWidth * iHeight];
	ReadDataFromTextFile(srcTxtFile_Minu, image1, iWidth, iHeight);

	unsigned char* thin = new unsigned char[iWidth * iHeight];
	ReadDataFromTextFile(srcTxtFile_Thin, thin, iWidth, iHeight);

	///特征过滤
	MINUTIAE* minutiaes = new MINUTIAE[minuCount];
	// 修复：正确的memset用法
	memset(minutiaes, 0, sizeof(MINUTIAE) * minuCount);

	// 修复：明确调用全局函数
	::MinuFilter(image1, thin, minutiaes, minuCount, iWidth, iHeight);

	//保存模板文件
	SaveMinutiae(minutiaes, minuCount, dstMdlFile);

	//生成结果图像
	unsigned char* image2 = new unsigned char[iWidth * iHeight];
	memset(image2, 0, iWidth * iHeight);
	for (int i = 0; i < minuCount; i++)
	{
		image2[(minutiaes[i].y - 1) * iWidth + (minutiaes[i].x - 1)] = 0xff;
	}
	//保存结果数据(TXT 文件)
	SaveDataToTextFile(dstTxtFile, image2, iWidth, iHeight);

	//保存结果图像(BMP 文件,仅用于显示)
	SaveDataToImageFile(srcImgFile, dstImgFile, image2);

	//释放空间
	delete[] image1;
	delete[] thin;
	delete[] minutiaes;
	delete[] image2;
	//返回操作成败状态
	sprintf_s(info, MAX_PATH, "完成特征过滤.");
	return 0;
}

int GetNewIndexInDB()
{
	//从 index 文件中读取最后一条记录的编号
	int sNo = 0;
	char name[MAX_PATH] = { 0 }, srcFile[MAX_PATH] = { 0 }, mdlFile[MAX_PATH] = { 0 };
	FILE* index = fopen(DB_INDEX_TXT, "r");
	while (!feof(index))
	{
		fscanf(index, "%d %s %s %s\n", &sNo, srcFile, mdlFile, name);
	}
	fclose(index);
	//生成新编号
	sNo = sNo + 1;
	//返回新编号
	return sNo;
}
//特征入库单步测试
//参数:userName(登记人姓名),info(返回操作成功或失败提示信息)
int Step12_Enroll(char* userName, char* info)
{
	//设置输入文件名
	char srcImgFile[MAX_PATH] = { STEP_IMG_1 };//源图文件名
	char srcMdlFile[MAX_PATH] = { STEP_IMG_11_MDL };//模板文件名
	//获得数据库内新指纹记录编号
	int sNo = GetNewIndexInDB();
	//设置用户名/源图文件名/模板文件名等需要存入数据库的指纹登记信息
	char regName[MAX_PATH] = { 0 };//登记人姓名
	char dstImgFile[MAX_PATH] = { 0 };//源图文件
	char dstMdlFile[MAX_PATH] = { 0 };//源模板文件
	sprintf(regName, userName);//直接复制界面输入内容
	sprintf(dstImgFile, "%s%d.bmp", DB_DIR, sNo);//存入数据库文件夹内,以编号命名
	sprintf(dstMdlFile, "%s%d.mdl", DB_DIR, sNo);//存入数据库文件夹内,以编号命名
	//保存原始图像
	CopyFile(ToWideChar(srcImgFile), ToWideChar(dstImgFile), false);
	//保存模板文件
	CopyFile(ToWideChar(srcMdlFile), ToWideChar(dstMdlFile), false);
	//指纹登记信息写入数据库索引文件
	FILE* index = fopen(DB_INDEX_TXT, "a");//追加模式写入
	fprintf(index, "%d %s %s %s\n", sNo, dstImgFile, dstMdlFile, regName);
	fclose(index);
	sprintf(info, "完成特征入库.");
	return 0;
}

char* ToChar(wchar_t* str)
{
	int num = WideCharToMultiByte(0, 0, str, -1, NULL, 0, NULL, false);
	char* chStr = new char[num];
	WideCharToMultiByte(0, 0, str, -1, chStr, num, NULL, false);
	return chStr;
}

void CFingerDlg::OnBnClickedBtnStep12a()
{
	//初始化操作结果信息
	char info[MAX_PATH] = { 0 };
	//获得界面输入内容
	UpdateData(true);
	//特征入库
	Step12_Enroll(ToChar(m_name.GetBuffer()), info);
	//显示操作结果信息
	m_staticInfo.SetWindowText(ToWideChar(info));

	//显示图像
	ShowImageInCtrl(m_picCtrl1, STEP_IMG_1);//显示原始指纹图像
	ShowImageInCtrl(m_picCtrl2, STEP_IMG_11);//显示指纹特征图像
}

//--------------------- 3.23 ------------------------

//计算角度弧度
//Angle2Points(函数用于计算连接两个坐标点的线段的角度，其函数定义如下：
//(x1,y1:端点1横坐标,端点1纵坐标;x2,y2:端点2横坐标,端点2纵坐标)
float Angle2Points(int x1, int y1, int x2, int y2)
{
	float dX = x2 - x1;
	float dY = y2 - y1;
	const float PI = 3.141592654f;
	float theta = 0.0f;

	if (dX < 0.0f && dY > 0)
	{
		theta = atan2(-1.0f * dY, dX);
	}
	else if (dY < 0.0f && dX < 0)
	{
		theta = PI - atan2(-1.0f * dY, -1.0f * dX);
	}
	else if (dY > 0.0f && dX < 0)
	{
		theta = 2 * atan2(-1.0f * dX, dY);
	}
	else if (dY > 0.0f && dX == 0)
	{
		theta = PI / 2;
	}
	else if (dX == 0)
	{
		theta = PI - atan2(dY, dX);
	}
	else
	{
		theta = 0.0f;
	}
	return theta;
}
//构建特征点相邻关系
//minutiae(特征点数组), minCount(特征点数量)
int BuildNabors(MINUTIAE * minutiae, int minCount)
{
	//定义变量
	const int MAX_NEIGHBOR_EACH = 10;//每个特征点最多保存10个相邻特征点
	int x1, x2, y1, y2;
	int* pFlag = new int[minCount];//相邻标记数组(标记值:0-不相邻,1-相邻)

	//遍历特征点数组
	for (int i = 0; i < minCount; i++)
	{
		//获取当前特征点信息
		x1 = minutiae[i].x;
		y1 = minutiae[i].y;

		//初始化当前特征点的相邻标记数组
		memset(pFlag, 0, sizeof(int) * minCount);//初始化为全0(不相邻)
		pFlag[i] = 1;//将自身标记为"相邻"

		//修复内存泄漏：如果neibors已经分配，先释放之前的内存
		if (minutiae[i].neibors != NULL)
		{
			delete[] minutiae[i].neibors;
			minutiae[i].neibors = NULL;
		}

		//为当前特征点创建并初始化相邻特征点结构数组
		minutiae[i].neibors = new NEIGHBOR[MAX_NEIGHBOR_EACH];//创建相邻特征点结构数组
		if (minutiae[i].neibors == NULL)
		{
			return -1;
		}
		memset(minutiae[i].neibors, 0, sizeof(NEIGHBOR) * MAX_NEIGHBOR_EACH);//初始化数组

		//查找和保存10个相邻特征点
		for (int neighborNo = 0; neighborNo < MAX_NEIGHBOR_EACH; neighborNo++)//重复10次
		{
			//初始化最小间距和对应特征点下标
			int minDistanceSquared = 1000000;//最小间距的平方（使用更大的初始值）
			int minNo = 0;//最小间距对应的特征点下标

			//查找相邻特征点之外的最近的不相邻特征点
			for (int j = 0; j < minCount; j++)//每次都遍历所有特征点
			{
				//跳过失找到的相邻特征点
				if (pFlag[j] == 1)//(标记值:0-不相邻,1-相邻)
				{
					continue;
				}

				//获取特征点2的信息
				x2 = minutiae[j].x;
				y2 = minutiae[j].y;

				//计算两点间距的平方
				int distanceSquared = (x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1);
				if (distanceSquared < minDistanceSquared)
				{
					minDistanceSquared = distanceSquared;
					minNo = j;
				}
			}

			pFlag[minNo] = 1; // 将找到的最近的不相邻特征点的标记设置为"相邻"
			minutiae[i].neibors[neighborNo].x = minutiae[minNo].x; // 横坐标(列坐标)
			minutiae[i].neibors[neighborNo].y = minutiae[minNo].y; // 纵坐标(行坐标)
			minutiae[i].neibors[neighborNo].type = minutiae[minNo].type; // 特征点类型(端点、分叉点)
			minutiae[i].neibors[neighborNo].Theta = Angle2Points(minutiae[minNo].x, minutiae[minNo].y, x1, y1); // 两点连线角度(弧度)
			minutiae[i].neibors[neighborNo].Theta2Ridge = minutiae[i].theta - minutiae[minNo].theta; // 两点脊线方向夹角(弧度)
			minutiae[i].neibors[neighborNo].ThetaThisNibor = minutiae[minNo].theta; // 相邻特征点的脊线方向(弧度)
			minutiae[i].neibors[neighborNo].distance = (int)sqrt((float)minDistanceSquared); // 两点实际距离
		}
	}
	delete[]pFlag;
	return 0;
}


//角度归一化函数：将角度差归一化到[-PI, PI]范围内
float NormalizeAngleDiff(float angle)
{
	const float PI = 3.141592654f;
	while (angle > PI) angle -= 2 * PI;
	while (angle < -PI) angle += 2 * PI;
	return fabs(angle); // 返回绝对值
}

//特征匹配相似度计算（改进版）
//Width(图像宽度),Height(图像高度),minutiae1(指纹一的特征点数组),count1(指纹一的特征点数量),minutiae2(指纹二的特征点数组),count2(指纹二的特征点数量)
float MinuSimilarity(int Width, int Height, MINUTIAE* minutiae1, int count1,
	MINUTIAE* minutiae2, int count2)
{
	const int MAX_SIMILAR_PAIR = 100; // 最多保存100对配对相似特征点
	const int MAX_NEIGHBOR_EACH = 10; // 每个特征点最多保存10个相邻特征点
	const int MIN_MATCH_PAIRS = 4;    // 最少需要的匹配点对数量

	// 参数验证
	if (minutiae1 == NULL || minutiae2 == NULL || count1 <= 0 || count2 <= 0)
	{
		return 0.0f;
	}

	// 特征点数量过少时直接返回0
	if (count1 < MIN_MATCH_PAIRS || count2 < MIN_MATCH_PAIRS)
	{
		return 0.0f;
	}

	// 构建特征点相邻关系
	BuildNabors(minutiae1, count1);
	if (minutiae1 != minutiae2 || count1 != count2)
	{
		BuildNabors(minutiae2, count2);
	}

	// 选择基准特征和参考特征
	MINUTIAE* baseMinutiae;
	MINUTIAE* refMinutiae;
	int baseAccount, refAccount;
	if (count1 < count2)
	{
		baseMinutiae = minutiae1;
		baseAccount = count1;
		refMinutiae = minutiae2;
		refAccount = count2;
	}
	else
	{
		baseMinutiae = minutiae2;
		baseAccount = count2;
		refMinutiae = minutiae1;
		refAccount = count1;
	}

	// 创建参考点已匹配标记数组（唯一性约束）
	bool* refMatched = new bool[refAccount];
	memset(refMatched, 0, sizeof(bool) * refAccount);

	// 匹配结果存储
	int similarPair[MAX_SIMILAR_PAIR][2];
	float pairScores[MAX_SIMILAR_PAIR]; // 存储每对匹配的得分
	int totalSimilarPairs = 0;
	float totalMatchScore = 0.0f;

	// 匹配阈值（更严格）
	const float DIST_THRESHOLD = 12.0f;        // 距离差阈值（像素）
	const float ANGLE_THRESHOLD = 0.30f;       // 角度差阈值（弧度，约17度）
	const float RIDGE_ANGLE_THRESHOLD = 0.40f; // 脊线方向角度差阈值（弧度，约23度）
	const float MIN_POINT_SCORE = 60.0f;       // 单点最低匹配分数
	const int MIN_NEIGHBOR_MATCH = 4;          // 最少需要匹配的相邻点数量

	// 遍历基准点数组
	for (int i = 0; i < baseAccount; i++)
	{
		NEIGHBOR* baseNeighbors = baseMinutiae[i].neibors;
		if (baseNeighbors == NULL) continue;

		int baseType = baseMinutiae[i].type;
		float baseTheta = baseMinutiae[i].theta;

		float bestMatchScore = 0.0f;
		int bestMatchIdx = -1;
		int bestNeighborMatchCount = 0;

		// 在参考点数组中寻找最佳匹配
		for (int j = 0; j < refAccount; j++)
		{
			// 唯一性约束：跳过已匹配的参考点
			if (refMatched[j]) continue;

			NEIGHBOR* refNeighbors = refMinutiae[j].neibors;
			if (refNeighbors == NULL) continue;

			// 首先检查特征点类型是否匹配
			if (baseMinutiae[i].type != refMinutiae[j].type) continue;

			// 检查脊线方向是否相近
			float thetaDiff = NormalizeAngleDiff(baseTheta - refMinutiae[j].theta);
			if (thetaDiff > RIDGE_ANGLE_THRESHOLD * 1.5f) continue;

			float matchScore = 0.0f;
			int neighborMatchCount = 0;

			// 统计相邻点匹配情况
			bool* neighborUsed = new bool[MAX_NEIGHBOR_EACH];
			memset(neighborUsed, 0, sizeof(bool) * MAX_NEIGHBOR_EACH);

			for (int m = 0; m < MAX_NEIGHBOR_EACH; m++)
			{
				float bestNeighborScore = 0.0f;
				int bestNeighborIdx = -1;

				for (int n = 0; n < MAX_NEIGHBOR_EACH; n++)
				{
					// 跳过已使用的相邻点（相邻点唯一性）
					if (neighborUsed[n]) continue;

					// 首先检查相邻点类型是否匹配
					if (baseNeighbors[m].type != refNeighbors[n].type) continue;

					// 计算距离差异
					float distDiff = fabs((float)(baseNeighbors[m].distance - refNeighbors[n].distance));
					if (distDiff >= DIST_THRESHOLD) continue;

					// 计算角度差异
					float theta1 = NormalizeAngleDiff(baseNeighbors[m].Theta - refNeighbors[n].Theta);
					float theta2 = NormalizeAngleDiff(baseNeighbors[m].Theta2Ridge - refNeighbors[n].Theta2Ridge);
					float theta3 = NormalizeAngleDiff(baseNeighbors[m].ThetaThisNibor - refNeighbors[n].ThetaThisNibor);

					// 所有角度必须在阈值内
					if (theta1 >= ANGLE_THRESHOLD || theta2 >= RIDGE_ANGLE_THRESHOLD || theta3 >= ANGLE_THRESHOLD)
						continue;

					// 计算匹配得分（满分100）
					float neighborScore = 0.0f;

					// 距离匹配得分（最多30分）
					neighborScore += (1.0f - distDiff / DIST_THRESHOLD) * 30.0f;

					// 连线角度匹配得分（最多25分）
					neighborScore += (1.0f - theta1 / ANGLE_THRESHOLD) * 25.0f;

					// 脊线方向夹角匹配得分（最多25分）
					neighborScore += (1.0f - theta2 / RIDGE_ANGLE_THRESHOLD) * 25.0f;

					// 相邻点脊线方向匹配得分（最多20分）
					neighborScore += (1.0f - theta3 / ANGLE_THRESHOLD) * 20.0f;

					if (neighborScore > bestNeighborScore)
					{
						bestNeighborScore = neighborScore;
						bestNeighborIdx = n;
					}
				}

				// 如果找到有效匹配
				if (bestNeighborIdx >= 0 && bestNeighborScore >= 50.0f)
				{
					neighborUsed[bestNeighborIdx] = true;
					matchScore += bestNeighborScore;
					neighborMatchCount++;
				}
			}

			delete[] neighborUsed;

			// 计算平均匹配得分
			if (neighborMatchCount >= MIN_NEIGHBOR_MATCH)
			{
				float avgScore = matchScore / neighborMatchCount;
				// 综合考虑匹配数量和质量
				float combinedScore = avgScore * (0.5f + 0.5f * neighborMatchCount / MAX_NEIGHBOR_EACH);

				if (combinedScore > bestMatchScore)
				{
					bestMatchScore = combinedScore;
					bestMatchIdx = j;
					bestNeighborMatchCount = neighborMatchCount;
				}
			}
		}

		// 如果找到足够好的匹配
		if (bestMatchIdx >= 0 && bestMatchScore >= MIN_POINT_SCORE)
		{
			if (totalSimilarPairs < MAX_SIMILAR_PAIR)
			{
				similarPair[totalSimilarPairs][0] = i;
				similarPair[totalSimilarPairs][1] = bestMatchIdx;
				pairScores[totalSimilarPairs] = bestMatchScore;
				totalMatchScore += bestMatchScore;
				totalSimilarPairs++;
				refMatched[bestMatchIdx] = true; // 标记该参考点已被匹配
			}
		}
	}

	delete[] refMatched;

	// ******************************
	// 改进的相似度计算（百分制）
	// ******************************
	float similarity = 0.0f;

	// 匹配点对数量不足，直接返回低分
	if (totalSimilarPairs < MIN_MATCH_PAIRS)
	{
		// 即使有少量匹配也给一个很低的分数
		similarity = (float)totalSimilarPairs * 5.0f;
		return similarity;
	}

	// 计算匹配率（匹配点对数 / 较少特征点数）
	float matchRatio = (float)totalSimilarPairs / (float)min(baseAccount, refAccount);

	// 计算平均匹配质量
	float avgMatchQuality = totalMatchScore / totalSimilarPairs;

	// 相似度计算：
	// 1. 匹配率贡献（最多50分）- 匹配的特征点越多越好
	float ratioScore = matchRatio * 50.0f;

	// 2. 匹配质量贡献（最多40分）- 匹配的质量越高越好
	float qualityScore = (avgMatchQuality / 100.0f) * 40.0f;

	// 3. 绝对数量奖励（最多10分）- 匹配点对超过一定数量给额外分
	float bonusScore = 0.0f;
	if (totalSimilarPairs >= 8) bonusScore = 10.0f;
	else if (totalSimilarPairs >= 6) bonusScore = 6.0f;
	else if (totalSimilarPairs >= 4) bonusScore = 3.0f;

	similarity = ratioScore + qualityScore + bonusScore;

	// 确保在0-100范围内
	if (similarity > 100.0f) similarity = 100.0f;
	if (similarity < 0.0f) similarity = 0.0f;

	return similarity;
}

//读取特征模板文件
//读取特征模板文件名,minutiae(特征点数组)
//成功读取特征模板文件
int ReadMinutiae(char* fileName, MINUTIAE * *minutiae)
{
	//打开文件(二进制读取方式)
	FILE* fp = fopen(fileName, "rb");
	if (fp == NULL)
	{
		return -1;
	}

	//统一整体读取所有特征点的结构体数据
	//修复：文件标记必须与SaveMinutiae中的一致！
	const int TemplateFileFlag = 0x3571027f;
	int fileFlag;
	fread(&fileFlag, sizeof(int), 1, fp);//读取特征模板文件中标记
	if (fileFlag != TemplateFileFlag)
	{
		fclose(fp);
		return -2;
	}

	int account;
	fread(&account, sizeof(int), 1, fp);//读取特征点数量
	*minutiae = new MINUTIAE[account];//创建特征点的数组
	if (*minutiae == NULL)
	{
		fclose(fp);
		return -3;
	}

	//逐一遍取所有特征点
	for (int i = 0; i < account; i++)//逐一遍取所有特征点
	{
		fread(&(*minutiae)[i], sizeof(MINUTIAE), 1, fp);//整体读取特征点结构
	}

	//关闭文件
	fclose(fp);
	return account;
}

#define STEP_IMG_12 "temp\\Step12_Result.bmp"
//特征匹配单步测试
//参数:info(返回操作成功或失败提示信息)
int Step12_Match(char* info)
{
	//设置输入输出文件名
	char srcImgFile[MAX_PATH] = { STEP_IMG_1 };//源图文件名
	char srcMdlFile[MAX_PATH] = { STEP_IMG_11_MDL };//模板文件名
	char dstImgFile[MAX_PATH] = { STEP_IMG_12 };//结果图文件名

	//读取图像参数
	int Width, Height, Depth;
	ReadBMPImgFilePara(srcImgFile, Width, Height, Depth);

	//读取指纹特征数据
	MINUTIAE* minu = NULL;
	int minuAccount = ReadMinutiae(srcMdlFile, &minu);
	// 将原来的相似度阈值改为百分制
	const float SIMILAR_THRED = 55.0f; // 百分制，55分以上认为匹配成功
	
	//检查读取是否成功
	if (minuAccount <= 0 || minu == NULL)
	{
		if (minu != NULL)
		{
			delete[] minu;
			minu = NULL;
		}
		sprintf(info, "读取特征模板失败，错误代码: %d", minuAccount);
		return -1;
	}
	
	//检查特征点数量是否合理（防止文件损坏导致异常大的值）
	const int MAX_REASONABLE_MINUTIAE = 5000; // 合理的最大特征点数量
	if (minuAccount > MAX_REASONABLE_MINUTIAE)
	{
		//释放已分配的内存
		delete[] minu;
		minu = NULL;
		sprintf(info, "特征点数量异常: %d，可能文件损坏", minuAccount);
		return -2;
	}

	//特征匹配(此处仅测试自身与自身匹配)
	float similar = MinuSimilarity(Width, Height, minu, minuAccount, minu, minuAccount);

	//释放内存空间：先释放neibors内存，再释放minu数组
	if (minu != NULL)
	{
		//释放每个特征点的neibors内存
		for (int i = 0; i < minuAccount; i++)
		{
			if (minu[i].neibors != NULL)
			{
				delete[] minu[i].neibors;
				minu[i].neibors = NULL;
			}
		}
		//释放特征点数组
		delete[] minu;
		minu = NULL;
	}

	//保存匹配结果图像（确保文件存在，即使匹配失败也显示源图像）
	//检查源文件是否存在，如果存在则复制
	if (GetFileAttributes(ToWideChar(srcImgFile)) != INVALID_FILE_ATTRIBUTES)
	{
		CopyFile(ToWideChar(srcImgFile), ToWideChar(dstImgFile), false);//复制文件
	}

	//返回操作成败状态
	if (similar < SIMILAR_THRED)
	{
		sprintf(info, "匹配失败.");
		return -3;
	}

	sprintf(info, "匹配成功：相似度 [%.2f]", similar);
	return 0;
}

#include <io.h> //for filelength()
bool EmptyDB()
{
	//打开文件
	char indexFile[MAX_PATH] = { DB_INDEX_TXT };//指纹库索引文件
	FILE* pFile = fopen(indexFile, "r");
	if (!pFile)//若索引文件不存在或存在异常,则指纹库为空
	{
		return true;
	}
	//判断指纹库是否为空(索引文件内容是否为空)
	int size = _filelength(_fileno(pFile));//文件长度(以字节为单位)
	bool bEmpty = (size < 1) ? true : false;//若索引文件内容为空,则指纹库为空
	//关闭文件
		fclose(pFile);
	//返回判断结果
	return bEmpty;

}
//指纹库预检(判断指纹库是否为空)

 
int Step12_Identify(char* info)
{
	//设置输入输出文件名
	char srcImgFile[MAX_PATH] = { STEP_IMG_1 };//源图文件名
	char srcMdlFile[MAX_PATH] = { STEP_IMG_11_MDL };//源图指纹特征文件名
	char dstImgFile[MAX_PATH] = { STEP_IMG_12 };//结果图文件名
	char dstMdlFile[MAX_PATH] = { 0 };//结果图指纹特征文件名
	// 将原来的相似度阈值改为百分制
	const float SIMILAR_THRED = 55.0f; // 百分制，55分以上认为匹配成功
	//指纹库预检(判断指纹库是否为空)
	EmptyDB();

	//读取图像數
	int iWidth, iHeight, iDepth;
	ReadBMPImgFilePara(srcImgFile, iWidth, iHeight, iDepth);
	//读取指纹特征数据
	MINUTIAE* minu1 = NULL, * minu2 = NULL;
	int minuAccount1 = 0, minuAccount2 = 0;
	minuAccount1 = ReadMinutiae(srcMdlFile, &minu1);
	
	//检查读取是否成功
	if (minuAccount1 <= 0 || minu1 == NULL)
	{
		if (minu1 != NULL)
		{
			delete[] minu1;
			minu1 = NULL;
		}
		sprintf(info, "读取源特征模板失败，错误代码: %d", minuAccount1);
		return -1;
	}
	
	//检查特征点数量是否合理
	const int MAX_REASONABLE_MINUTIAE = 5000;
	if (minuAccount1 > MAX_REASONABLE_MINUTIAE)
	{
		delete[] minu1;
		minu1 = NULL;
		sprintf(info, "源特征点数量异常: %d", minuAccount1);
		return -2;
	}
	//特征识别
	int id = 0;
	char name[MAX_PATH] = { 0 }, src[MAX_PATH] = { 0 }, mdl[MAX_PATH] = { 0 };
	float maxSimilar = -1;
	int maxID = -1;
	char maxName[MAX_PATH] = { 0 }, maxSrc[MAX_PATH] = { 0 };
	FILE* index = fopen(DB_INDEX_TXT, "r");//打开指纹库索引文件
	while (!feof(index))
	{
		//读取指纹记录信息(指纹编号/指纹图像文件名/特征模板文件名/登记人姓名)
		fscanf(index, "%d %s %s %s\n", &id, src, mdl, name);
		sprintf(dstMdlFile, mdl);
		if (minu2 != NULL)
		{
			//释放每个特征点的neibors内存
			for (int i = 0; i < minuAccount2; i++)
			{
				if (minu2[i].neibors != NULL)
				{
					delete[] minu2[i].neibors;
					minu2[i].neibors = NULL;
				}
			}
			delete[] minu2;
			minu2 = NULL;
			minuAccount2 = 0;
		}
		//从特征模板文件中读取指纹特征
		minuAccount2 = ReadMinutiae(dstMdlFile, &minu2);
		
		//检查读取是否成功
		if (minuAccount2 <= 0 || minu2 == NULL)
		{
			//读取失败，跳过这条记录
			continue;
		}
		
		//检查特征点数量是否合理
		if (minuAccount2 > MAX_REASONABLE_MINUTIAE)
		{
			//释放已分配的内存
			for (int i = 0; i < minuAccount2; i++)
			{
				if (minu2[i].neibors != NULL)
				{
					delete[] minu2[i].neibors;
					minu2[i].neibors = NULL;
				}
			}
			delete[] minu2;
			minu2 = NULL;
			minuAccount2 = 0;
			continue; // 跳过异常记录
		}
		
		//特征匹配
		float similar = MinuSimilarity(iWidth, iHeight, minu1, minuAccount1, minu2, minuAccount2);

		//保存相似度最高的指纹记录信息
		if (similar > maxSimilar)
		{
			maxSimilar = similar;
			maxID = id;
			sprintf(maxName, name);
			sprintf(maxSrc, src);
		}
	}

	fclose(index);//关闭文件
//释放内存空间
	if (minu1 != NULL)
	{
		//释放每个特征点的neibors内存
		for (int i = 0; i < minuAccount1; i++)
		{
			if (minu1[i].neibors != NULL)
			{
				delete[] minu1[i].neibors;
				minu1[i].neibors = NULL;
			}
		}
		delete[] minu1;
		minu1 = NULL;
	}
	if (minu2 != NULL)
	{
		//释放每个特征点的neibors内存
		for (int i = 0; i < minuAccount2; i++)
		{
			if (minu2[i].neibors != NULL)
			{
				delete[] minu2[i].neibors;
				minu2[i].neibors = NULL;
			}
		}
		delete[] minu2;
		minu2 = NULL;
	}
	//返回识别结果
	if (maxID < 0 || maxSimilar < SIMILAR_THRED)
	{
		sprintf(info, "识别失败.");
		return -2;
	}

	CopyFile(ToWideChar(maxSrc), ToWideChar(dstImgFile), false);//复制识别结果图像
	sprintf(info, "识别成功.识别结果:姓名 [%s],目标指纹[%s], 相似度 [%.2f].",
		maxName, maxSrc, maxSimilar);
	return 0;
}

void CFingerDlg::OnBnClickedBtnStep12b()
{
	//初始化操作结果信息
	char info[MAX_PATH] = { 0 };

	Step12_Match(info);//特征匹配
	//Step12_Identify(info);//指纹识别

	//显示操作结果信息
	m_staticInfo.SetWindowText(ToWideChar(info));

	//显示图像
	ShowImageInCtrl(m_picCtrl1,STEP_IMG_11);//显示原始指纹图像
	ShowImageInCtrl(m_picCtrl2,STEP_IMG_12);//显示指纹特征图像
}



//---------------------  3.25  ------------------------
//指纹登记过程集成
//regName(登记人姓名),srcImgFile(源图文件名),outImgFile(特征结果图文件名),info(返回操作成功或失败提示信息),bSaveImg(是否保存所有中间结果图像)
int Enroll(char* regName, char* srcImgFile, char* outImgFile, char* info, bool bSaveImg)
{
	// 第0步：设置中间结果文件名
	char stepTxtFile1[MAX_PATH] = { STEP_TXT_1 };
	char stepTxtFile2[MAX_PATH] = { STEP_TXT_2 };
	char stepTxtFile3[MAX_PATH] = { STEP_TXT_3 };
	char stepTxtFile4[MAX_PATH] = { STEP_TXT_4 };
	char stepTxtFile5[MAX_PATH] = { STEP_TXT_5 };
	char stepTxtFile6[MAX_PATH] = { STEP_TXT_6 };
	char stepTxtFile7[MAX_PATH] = { STEP_TXT_7 };
	char stepTxtFile8[MAX_PATH] = { STEP_TXT_8 };
	char stepTxtFile9[MAX_PATH] = { STEP_TXT_9 };
	char stepTxtFile10[MAX_PATH] = { STEP_TXT_10 };
	char stepTxtFile11[MAX_PATH] = { STEP_TXT_11 };

	char stepImgFile1[MAX_PATH] = { STEP_IMG_1 };
	char stepImgFile2[MAX_PATH] = { STEP_IMG_2 };
	char stepImgFile3[MAX_PATH] = { STEP_IMG_3 };
	char stepImgFile4[MAX_PATH] = { STEP_IMG_4 };
	char stepImgFile5[MAX_PATH] = { STEP_IMG_5 };
	char stepImgFile6[MAX_PATH] = { STEP_IMG_6 };
	char stepImgFile7[MAX_PATH] = { STEP_IMG_7 };
	char stepImgFile8[MAX_PATH] = { STEP_IMG_8 };
	char stepImgFile9[MAX_PATH] = { STEP_IMG_9 };
	char stepImgFile10[MAX_PATH] = { STEP_IMG_10 };
	char stepImgFile11[MAX_PATH] = { STEP_IMG_11 };
	char stepImgFile12[MAX_PATH] = { STEP_IMG_12 };

	char stepMdlFile11[MAX_PATH] = { STEP_IMG_11_MDL };


	// 第1步：图像载入，读取源图数据和参数信息
	int iWidth, iHeight, iDepth;
	ReadBMPImgFilePara(srcImgFile, iWidth, iHeight, iDepth);

	unsigned char* image1 = new unsigned char[iWidth * iHeight];
	unsigned char* image2 = new unsigned char[iWidth * iHeight];
	ReadBMPImgFileData(srcImgFile, image1);

	memset(image2, 0, iWidth * iHeight);
	if (bSaveImg)
	{
		CopyFile(ToWideChar(srcImgFile), ToWideChar(stepImgFile1), false);
		SaveDataToTextFile(stepTxtFile1, image1, iWidth, iHeight);
	}


	// 第2步：中值滤波
	MidFilter(image1, image2, iWidth, iHeight);
	if (bSaveImg)
	{
		SaveDataToImageFile(srcImgFile, stepImgFile2, image2);
		SaveDataToTextFile(stepTxtFile2, image2, iWidth, iHeight);
	}


	// 第3步：直方图均衡化
	memcpy(image1, image2, sizeof(unsigned char) * iWidth * iHeight);
	HistoNormalize(image1, image2, iWidth, iHeight);
	if (bSaveImg)
	{
		SaveDataToImageFile(srcImgFile, stepImgFile3, image2);
		SaveDataToTextFile(stepTxtFile3, image2, iWidth, iHeight);
	}


	// 第4步：方向计算
	memcpy(image1, image2, sizeof(unsigned char) * iWidth * iHeight);
	float* tmpDirection = new float[iWidth * iHeight];
	float* direction = new float[iWidth * iHeight];
	ImgDirection(image1, tmpDirection, iWidth, iHeight);
	DircLowPass(tmpDirection, direction, iWidth, iHeight);
	if (bSaveImg)
	{
		const int DIRECTION_SCALE = 100;
		SaveDataToImageFile(srcImgFile, stepImgFile4, direction, DIRECTION_SCALE);
		SaveDataToTextFile(stepTxtFile4, direction, iWidth, iHeight);
	}
	delete[] tmpDirection;


	// 第5步：频率计算
	memcpy(image1, image2, sizeof(unsigned char) * iWidth * iHeight);
	float* frequency = new float[iWidth * iHeight];
	Frequency(image1, direction, frequency, iWidth, iHeight);
	if (bSaveImg)
	{
		const int FREQUENCY_SCALE = 1000;
		SaveDataToImageFile(srcImgFile, stepImgFile5, frequency, FREQUENCY_SCALE);
		SaveDataToTextFile(stepTxtFile5, frequency, iWidth, iHeight);
	}


	// 第6步：掩码计算
	memcpy(image1, image2, sizeof(unsigned char) * iWidth * iHeight);
	unsigned char* mask = new unsigned char[iWidth * iHeight];
	GetMask(image1, direction, frequency, mask, iWidth, iHeight);
	if (bSaveImg)
	{
		SaveDataToImageFile(srcImgFile, stepImgFile6, mask);
		SaveDataToTextFile(stepTxtFile6, mask, iWidth, iHeight);
	}


	// 第7步：Gabor滤波增强
	memcpy(image1, image2, sizeof(unsigned char) * iWidth * iHeight);
	GaborEnhance(image1, direction, frequency, mask, image2, iWidth, iHeight);
	if (bSaveImg)
	{
		SaveDataToImageFile(srcImgFile, stepImgFile7, image2);
		SaveDataToTextFile(stepTxtFile7, image2, iWidth, iHeight);
	}
	delete[] direction;
	delete[] frequency;
	delete[] mask;


	// 第8步：二值化
	memcpy(image1, image2, sizeof(unsigned char) * iWidth * iHeight);
	BinaryImg(image1, image2, iWidth, iHeight, 128);
	if (bSaveImg)
	{
		SaveDataToImageFile(srcImgFile, stepImgFile8, image2);
		SaveDataToTextFile(stepTxtFile8, image2, iWidth, iHeight);
	}


	// 第9步：细化
	memcpy(image1, image2, sizeof(unsigned char) * iWidth * iHeight);
	Thinning(image1, image2, iWidth, iHeight, 128);
	if (bSaveImg)
	{
		SaveDataToImageFile(srcImgFile, stepImgFile9, image2);
		SaveDataToTextFile(stepTxtFile9, image2, iWidth, iHeight);
	}
	unsigned char* thin = new unsigned char[iWidth * iHeight];
	memcpy(thin, image2, sizeof(unsigned char) * iWidth * iHeight);


	// 第10步：特征提取
	memcpy(image1, image2, sizeof(unsigned char) * iWidth * iHeight);
	int minuCount = Extract(image1, image2, iWidth, iHeight);
	if (minuCount <= 0)
	{
		sprintf_s(info, MAX_PATH, "特征提取失败：未提取到有效特征点");
		delete[] image1;
		delete[] image2;
		delete[] thin;
		return -3;
	}
	if (bSaveImg)
	{
		SaveDataToImageFile(srcImgFile, stepImgFile10, image2);
		SaveDataToTextFile(stepTxtFile10, image2, iWidth, iHeight);
	}


	// 第11步：特征过滤
	memcpy(image1, image2, sizeof(unsigned char) * iWidth * iHeight);
	MINUTIAE* minutiaes = new MINUTIAE[minuCount];
	memset(minutiaes, 0, sizeof(MINUTIAE) * minuCount);
	MinuFilter(image1, thin, minutiaes, minuCount, iWidth, iHeight);
	delete[] thin;
	SaveMinutiae(minutiaes, minuCount, stepMdlFile11);

	// 始终生成特征点图像用于显示（不管bSaveImg是否为true）
	memset(image2, 0, iWidth * iHeight);
	for (int i = 0; i < minuCount; i++)
	{
		image2[(minutiaes[i].y - 1) * iWidth + (minutiaes[i].x - 1)] = 0xff;
	}
	SaveDataToImageFile(srcImgFile, stepImgFile11, image2);
	
	if (bSaveImg)
	{
		SaveDataToTextFile(stepTxtFile11, image2, iWidth, iHeight);
	}
	strcpy_s(outImgFile, MAX_PATH, stepImgFile11);


	// 第12步：特征入库
	int sNo = GetNewIndexInDB();
	char dbImgFile[MAX_PATH] = { 0 };
	char dbMdlFile[MAX_PATH] = { 0 };
	sprintf_s(dbImgFile, MAX_PATH, "%s%d.bmp", DB_DIR, sNo);
	sprintf_s(dbMdlFile, MAX_PATH, "%s%d.mdl", DB_DIR, sNo);

	if (minuCount > 0)
	{
		// 保存原始指纹图像
		if (!CopyFile(ToWideChar(srcImgFile), ToWideChar(dbImgFile), false))
		{
			sprintf_s(info, MAX_PATH, "特征入库失败：无法保存原始指纹图像");
			delete[] image1;
			delete[] image2;
			delete[] minutiaes;
			return -4;
		}

		// 保存指纹特征模板文件
		if (!CopyFile(ToWideChar(stepMdlFile11), ToWideChar(dbMdlFile), false))
		{
			sprintf_s(info, MAX_PATH, "特征入库失败：无法保存特征模板文件");
			delete[] image1;
			delete[] image2;
			delete[] minutiaes;
			return -5;
		}

		// 写入数据库索引文件
		FILE* index = NULL;
		errno_t err = fopen_s(&index, DB_INDEX_TXT, "a");
		if (!index)
		{
			sprintf_s(info, MAX_PATH, "特征入库失败：无法打开索引文件");
			delete[] image1;
			delete[] image2;
			delete[] minutiaes;
			return -6;
		}
		fprintf(index, "%d %s %s %s\n", sNo, dbImgFile, dbMdlFile, regName);
		fclose(index);
	}


	// 释放空间
	delete[] image1;
	delete[] image2;
	delete[] minutiaes;

	sprintf_s(info, MAX_PATH, "指纹登记成功！");
	return 0;
}



void CFingerDlg::OnBnClickedBtnRegister()
{
	//初始化操作结果信息
	char info[MAX_PATH] = { 0 };
	//获得界面输入内容(登记人姓名)
	UpdateData(true);
	
	//改进点(1): 检查登记人姓名是否为空
	if (m_name.IsEmpty())
	{
		AfxMessageBox(_T("请输入登记人姓名！"));
		GetDlgItem(IDC_EDIT_NAME)->SetFocus();
		return;
	}
	
	UpdateStatusBar(_T("正在登记指纹..."));
	
	//实时采集图像
	char srcImgFile[MAX_PATH] = "capt.bmp";
	m_zkfpEng.SaveBitmap(ToWideChar(srcImgFile));
	
	//指纹登记
	bool bSaveImg = false;//是否保存中间结果图像
	char outImgFile[MAX_PATH] = { 0 };//指纹特征结果图像文件名
	int ret = Enroll(ToChar(m_name.GetBuffer()), srcImgFile, outImgFile, info, bSaveImg);//指纹登记

	//显示操作结果信息
	m_staticInfo.SetWindowText(ToWideChar(info));

	//显示原始指纹图像
	ShowImageInCtrl(m_picCtrl1, srcImgFile);
	
	//改进点(2): 只有登记成功才显示特征图像
	if (ret == 0 && strlen(outImgFile) > 0)  // 判断：返回0且生成了特征文件
	{
		ShowImageInCtrl(m_picCtrl2, outImgFile);
		SetResultStatus(1);  // 成功状态
		UpdateStatusBar(_T("指纹登记成功"));
	}
	else
	{
		//登记失败，显示空白图像
		ShowBlankImage(m_picCtrl2);
		SetResultStatus(2);  // 失败状态
		UpdateStatusBar(_T("指纹登记失败"));
	}
}

void CFingerDlg::OnBnClickedBtnAddImage()
{
	char info[MAX_PATH] = { 0 };
	// 获得界面输入内容(登记人姓名)
	UpdateData(true);
	
	// 检查登记人姓名是否为空
	CString strName = m_name;
	if (strName.IsEmpty())
	{
		AfxMessageBox(_T("请输入登记人姓名！"));
		GetDlgItem(IDC_EDIT_NAME)->SetFocus();
		return;
	}
	
	// 使用文件对话框选择指纹图像
	CFileDialog fileDlg(TRUE, _T("bmp"), _T("capt.bmp"),
		OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST,
		_T("指纹图像文件 (*.bmp)|*.bmp|所有文件 (*.*)|*.*||"));
	
	if (fileDlg.DoModal() != IDOK)
	{
		// 用户取消了文件选择
		return;
	}
	
	CString strSrcImgFile = fileDlg.GetPathName();
	
	// 使用更安全的路径转换方法
	char srcImgFile[MAX_PATH] = { 0 };
	// 使用 WideCharToMultiByte（推荐）
	WideCharToMultiByte(CP_ACP, 0, strSrcImgFile, -1, srcImgFile, MAX_PATH, NULL, NULL);
	
	// 添加文件存在性检查
	if (_access(srcImgFile, 0) != 0)
	{
		CString strError;
		strError.Format(_T("文件不存在或无法访问: %s"), strSrcImgFile);
		AfxMessageBox(strError);
		return;
	}
	
	// 指纹登记
	bool bSaveImg = false; // 是否保存中间结果图像
	char outImgFile[MAX_PATH] = { 0 }; // 指纹特征结果图像文件名
	
	// 进行指纹登记
	int result = Enroll(ToChar(strName.GetBuffer()), srcImgFile, outImgFile, info, bSaveImg);
	
	// 显示操作结果信息
	m_staticInfo.SetWindowText(ToWideChar(info));
	
	// 改进图像显示逻辑
	if (_access(srcImgFile, 0) == 0)
	{
		ShowImageInCtrl(m_picCtrl1, srcImgFile);
	}
	else
	{
		ShowBlankImage(m_picCtrl1);
		CString strError;
		strError.Format(_T("无法显示原始图像: %s"), CString(srcImgFile));
		AfxMessageBox(strError);
	}
	
	if (result == 0 && strlen(outImgFile) > 0 && _access(outImgFile, 0) == 0)
	{
		ShowImageInCtrl(m_picCtrl2, outImgFile);
		SetResultStatus(1);  // 成功状态
		UpdateStatusBar(_T("图像登记成功"));
	}
	else
	{
		// 登记失败，显示一个空白图像
		ShowBlankImage(m_picCtrl2);
		SetResultStatus(2);  // 失败状态
		UpdateStatusBar(_T("图像登记失败"));
	}
}

void CFingerDlg::OnBnClickedBtnMatchImage()
{
	//初始化操作结果信息
	char info[MAX_PATH] = { 0 };
	
	// 使用文件对话框选择指纹图像
	CFileDialog fileDlg(TRUE, _T("bmp"), _T("capt.bmp"),
		OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST,
		_T("指纹图像文件 (*.bmp)|*.bmp|所有文件 (*.*)|*.*||"));
	
	if (fileDlg.DoModal() != IDOK)
	{
		// 用户取消了文件选择
		return;
	}
	
	CString strSrcImgFile = fileDlg.GetPathName();
	
	// 使用更安全的路径转换方法
	char srcImgFile[MAX_PATH] = { 0 };
	// 使用 WideCharToMultiByte（推荐）
	WideCharToMultiByte(CP_ACP, 0, strSrcImgFile, -1, srcImgFile, MAX_PATH, NULL, NULL);
	
	// 添加文件存在性检查
	if (_access(srcImgFile, 0) != 0)
	{
		CString strError;
		strError.Format(_T("文件不存在或无法访问: %s"), strSrcImgFile);
		AfxMessageBox(strError);
		return;
	}
	
	UpdateStatusBar(_T("正在识别指纹..."));
	
	//指纹识别
	bool bSaveImg = false;//是否保存中间结果图像
	char outImgFile[MAX_PATH] = { 0 };//识别结果图像文件名
	int ret = Identify(srcImgFile, outImgFile, info, bSaveImg);//指纹识别
	
	//显示操作结果信息
	m_staticInfo.SetWindowText(ToWideChar(info));
	
	//改进图像显示逻辑
	if (_access(srcImgFile, 0) == 0)
	{
		ShowImageInCtrl(m_picCtrl1, srcImgFile);//显示原始指纹图像
	}
	else
	{
		ShowBlankImage(m_picCtrl1);
		CString strError;
		strError.Format(_T("无法显示原始图像: %s"), CString(srcImgFile));
		AfxMessageBox(strError);
	}
	
	if (ret == 0 && strlen(outImgFile) > 0 && _access(outImgFile, 0) == 0)
	{
		ShowImageInCtrl(m_picCtrl2, outImgFile);//显示识别结果图像
		SetResultStatus(1);  // 成功状态
		UpdateStatusBar(_T("图像识别成功"));
	}
	else
	{
		//识别失败，显示空白图像
		ShowBlankImage(m_picCtrl2);
		SetResultStatus(2);  // 失败状态
		UpdateStatusBar(_T("图像识别失败"));
	}
}

//------------------  3.26  ---------------------
//指纹识别过程集成
//srcImgFile(源图文件名),outImgFile(识别结果图文件名),info(返回操作成功或失败提示信息),bSaveImg(是否保存所有中间结果图像)
int Identify(char* srcImgFile, char* outImgFile, char* info, bool bSaveImg)
{
	//第0步:设置中间结果文件名
	//中间结果数据文件名
	char stepTxtFile1[MAX_PATH] = { STEP_TXT_1 };
	char stepTxtFile2[MAX_PATH] = { STEP_TXT_2 };
	char stepTxtFile3[MAX_PATH] = { STEP_TXT_3 };
	char stepTxtFile4[MAX_PATH] = { STEP_TXT_4 };
	char stepTxtFile5[MAX_PATH] = { STEP_TXT_5 };
	char stepTxtFile6[MAX_PATH] = { STEP_TXT_6 };
	char stepTxtFile7[MAX_PATH] = { STEP_TXT_7 };
	char stepTxtFile8[MAX_PATH] = { STEP_TXT_8 };
	char stepTxtFile9[MAX_PATH] = { STEP_TXT_9 };
	char stepTxtFile10[MAX_PATH] = { STEP_TXT_10 };
	char stepTxtFile11[MAX_PATH] = { STEP_TXT_11 };

	//中间结果图像文件名
	char stepImgFile1[MAX_PATH] = { STEP_IMG_1 };
	char stepImgFile2[MAX_PATH] = { STEP_IMG_2 };
	char stepImgFile3[MAX_PATH] = { STEP_IMG_3 };
	char stepImgFile4[MAX_PATH] = { STEP_IMG_4 };
	char stepImgFile5[MAX_PATH] = { STEP_IMG_5 };
	char stepImgFile6[MAX_PATH] = { STEP_IMG_6 };
	char stepImgFile7[MAX_PATH] = { STEP_IMG_7 };
	char stepImgFile8[MAX_PATH] = { STEP_IMG_8 };
	char stepImgFile9[MAX_PATH] = { STEP_IMG_9 };
	char stepImgFile10[MAX_PATH] = { STEP_IMG_10 };
	char stepImgFile11[MAX_PATH] = { STEP_IMG_11 };
	char stepImgFile12[MAX_PATH] = { STEP_IMG_12 };

	//指纹特征模板文件名
	char stepMdFile11[MAX_PATH] = { STEP_IMG_11_MDL };

	//指纹库预检(判断指纹库是否为空)
	EmptyDB();

	//检查源图像文件是否存在
	if (_access(srcImgFile, 0) != 0)
	{
		sprintf(info, "识别失败：未找到指纹图像文件 [%s]，请先从采集器获取图像。", srcImgFile);
		return -20;
	}

	//第1步:图像载入,读取源图数据和参数信息
	int iWidth = 0, iHeight = 0, iDepth = 0;
	int paraRet = ReadBMPImgFilePara(srcImgFile, iWidth, iHeight, iDepth);//读取源图参数信息
	if (paraRet != 0 || iWidth <= 0 || iHeight <= 0 || iDepth != 8)
	{
		sprintf(info, "识别失败：指纹图像不可用(错误码 %d)，请重新采集。", paraRet);
		return -21;
	}
	unsigned char* image1 = new unsigned char[iWidth * iHeight];
	unsigned char* image2 = new unsigned char[iWidth * iHeight];
	if (ReadBMPImgFileData(srcImgFile, image1) != 0)
	{
		delete[] image1;
		delete[] image2;
		sprintf(info, "识别失败：读取指纹图像数据出错，请重新采集。");
		return -22;
	}
	memset(image2, 0, iWidth * iHeight);//结果图初始化
	if (bSaveImg)
	{
		CopyFile(ToWideChar(srcImgFile), ToWideChar(stepImgFile1), false);
		SaveDataToTextFile(stepTxtFile1, image1, iWidth, iHeight);
	}

	//第2步:中值滤波
	MidFilter(image1, image2, iWidth, iHeight);//中值滤波
	if (bSaveImg)
	{
		SaveDataToImageFile(srcImgFile, stepImgFile2, image2);
		SaveDataToTextFile(stepTxtFile2, image2, iWidth, iHeight);
	}

	//第3步:直方图均衡化
	memcpy(image1, image2, sizeof(unsigned char) * iWidth * iHeight);//以第2步滤波结果为源图数据
	HistoNormalize(image1, image2, iWidth, iHeight);//直方图均衡化
	if (bSaveImg)
	{
		SaveDataToImageFile(srcImgFile, stepImgFile3, image2);
		SaveDataToTextFile(stepTxtFile3, image2, iWidth, iHeight);
	}

	//第4步:方向计算
	memcpy(image1, image2, sizeof(unsigned char) * iWidth * iHeight);//以第3步均衡化结果为源图数据
	float* tmpDirection = new float[iWidth * iHeight];
	float* direction = new float[iWidth * iHeight];
	ImgDirection(image1, tmpDirection, iWidth, iHeight);//方向计算
	DircLowPass(tmpDirection, direction, iWidth, iHeight);//方向低通滤波
	if (bSaveImg)
	{
		const int DIRECTION_SCALE = 100;//方向结果转换比例(仅用于结果显示)
		SaveDataToImageFile(srcImgFile, stepImgFile4, direction, DIRECTION_SCALE);
		SaveDataToTextFile(stepTxtFile4, direction, iWidth, iHeight);
	}
	delete[] tmpDirection;

	//第5步:频率计算
	memcpy(image1, image2, sizeof(unsigned char) * iWidth * iHeight);//以第3步均衡化结果为源图数据
	float* frequency = new float[iWidth * iHeight];
	Frequency(image1, direction, frequency, iWidth, iHeight);//频率计算
	if (bSaveImg)
	{
		const int FREQUENCY_SCALE = 1000;//频率结果转换比例(仅用于结果显示)
		SaveDataToImageFile(srcImgFile, stepImgFile5, frequency, FREQUENCY_SCALE);
		SaveDataToTextFile(stepTxtFile5, frequency, iWidth, iHeight);
	}

	//第6步:掩膜计算
	memcpy(image1, image2, sizeof(unsigned char) * iWidth * iHeight);//以第3步均衡化结果为源图数据
	unsigned char* mask = new unsigned char[iWidth * iHeight];
	GetMask(image1, direction, frequency, mask, iWidth, iHeight);//掩膜计算
	if (bSaveImg)
	{
		SaveDataToImageFile(srcImgFile, stepImgFile6, mask);
		SaveDataToTextFile(stepTxtFile6, mask, iWidth, iHeight);
	}

	//第7步:Gabor-滤波增强
	memcpy(image1, image2, sizeof(unsigned char) * iWidth * iHeight);//以第3步均衡化结果为源图数据
	GaborEnhance(image1, direction, frequency, mask, image2, iWidth, iHeight);//增强
	if (bSaveImg)
	{
		SaveDataToImageFile(srcImgFile, stepImgFile7, image2);
		SaveDataToTextFile(stepTxtFile7, image2, iWidth, iHeight);
	}
	delete[] direction;
	delete[] frequency;
	delete[] mask;

	//第8步:二值化
	memcpy(image1, image2, sizeof(unsigned char) * iWidth * iHeight);//以第7步Gabor滤波结果为源图数据
	BinaryImg(image1, image2, iWidth, iHeight, 128);//二值化
	if (bSaveImg)
	{
		SaveDataToImageFile(srcImgFile, stepImgFile8, image2);
		SaveDataToTextFile(stepTxtFile8, image2, iWidth, iHeight);
	}

	//第9步:细化
	memcpy(image1, image2, sizeof(unsigned char) * iWidth * iHeight);//以第8步二值化结果为源图数据
	Thinning(image1, image2, iWidth, iHeight, 128);//细化
	if (bSaveImg)
	{
		SaveDataToImageFile(srcImgFile, stepImgFile9, image2);
		SaveDataToTextFile(stepTxtFile9, image2, iWidth, iHeight);
	}
	unsigned char* thin = new unsigned char[iWidth * iHeight];
	memcpy(thin, image2, sizeof(unsigned char) * iWidth * iHeight);//保存细化结果

	//第10步:特征提取
	memcpy(image1, image2, sizeof(unsigned char) * iWidth * iHeight);//以第9步细化结果为源图数据
	int minuCount = Extract(image1, image2, iWidth, iHeight);//特征提取
	if (bSaveImg)
	{
		SaveDataToImageFile(srcImgFile, stepImgFile10, image2);
		SaveDataToTextFile(stepTxtFile10, image2, iWidth, iHeight);
	}
	//第11步:特征过滤
	memcpy(image1, image2, sizeof(unsigned char) * iWidth * iHeight);//以第10步特征提取结果为源图数据
	MINUTIAE* minutiaes = new MINUTIAE[minuCount];
	//修复：正确的memset用法
	memset(minutiaes, 0, sizeof(MINUTIAE) * minuCount);
	MinuFilter(image1, thin, minutiaes, minuCount, iWidth, iHeight);//特征过滤
	delete[] thin;
	if (bSaveImg)
	{
		SaveMinutiae(minutiaes, minuCount, stepMdFile11);//保存特征数据文件
	}
	memset(image2, 0, iWidth * iHeight);
	for (int i = 0; i < minuCount; i++)
	{
		//修复：添加括号，确保正确的运算符优先级
		image2[(minutiaes[i].y - 1) * iWidth + (minutiaes[i].x - 1)] = 0xff;
	}
	SaveDataToImageFile(srcImgFile, stepImgFile11, image2);
	SaveDataToTextFile(stepTxtFile11, image2, iWidth, iHeight);

	delete[] image1;
	delete[] image2;

	//第12步:特征识别
	int id = 0;
	char src[MAX_PATH], mdl[MAX_PATH], name[MAX_PATH];
	char maxSrc[MAX_PATH] = { 0 },maxName[MAX_PATH] = { 0 };
	int maxID = -1;
	float maxSimilar = -1;
	MINUTIAE* minutiaes2 = NULL;
	int minutCount2 = 0;

	//检查源特征数据是否有效
	const int MAX_REASONABLE_MINUTIAE = 5000;
	if (minuCount <= 0 || minutiaes == NULL || minuCount > MAX_REASONABLE_MINUTIAE)
	{
		sprintf(info, "源特征数据无效，特征点数量: %d", minuCount);
		return -12;
	}

	FILE* index = fopen(DB_INDEX_TXT, "r");//打开指纹库索引文件
	if (index == NULL)
	{
		sprintf(info, "无法打开指纹库索引文件");
		return -12;
	}
	
	while (!feof(index))
	{
		//读取指纹记录信息(指纹编号,指纹图像文件名,特征模板文件名,登记人姓名)
		fscanf(index, "%d %s %s %s\n", &id, src, mdl, name);

		//释放之前读取的特征数据内存（如果存在）
		if (minutiaes2 != NULL)
		{
			//释放每个特征点的neibors内存
			for (int i = 0; i < minutCount2; i++)
			{
				if (minutiaes2[i].neibors != NULL)
				{
					delete[] minutiaes2[i].neibors;
					minutiaes2[i].neibors = NULL;
				}
			}
			delete[] minutiaes2;
			minutiaes2 = NULL;
			minutCount2 = 0;
		}

		//从特征模板文件中读取指纹特征
		minutCount2 = ReadMinutiae(mdl, &minutiaes2);
		
		//检查读取是否成功
		if (minutCount2 <= 0 || minutiaes2 == NULL)
		{
			//读取失败，跳过这条记录
			continue;
		}
		
		//检查特征点数量是否合理
		if (minutCount2 > MAX_REASONABLE_MINUTIAE)
		{
			//释放已分配的内存
			delete[] minutiaes2;
			minutiaes2 = NULL;
			minutCount2 = 0;
			continue; // 跳过异常记录
		}

		//特征匹配
		float similar = MinuSimilarity(iWidth, iHeight, minutiaes, minuCount, minutiaes2, minutCount2);

		//保存相似度最高的指纹记录信息
		if (similar > maxSimilar)
		{
			maxSimilar = similar;
			maxID = id;
			sprintf(maxName, name);
			sprintf(maxSrc, src);
		}
	}
	fclose(index);//关闭文件
	
	//释放内存空间
	if (minutiaes != NULL)
	{
		//释放每个特征点的neibors内存
		for (int i = 0; i < minuCount; i++)
		{
			if (minutiaes[i].neibors != NULL)
			{
				delete[] minutiaes[i].neibors;
				minutiaes[i].neibors = NULL;
			}
		}
		delete[] minutiaes;
		minutiaes = NULL;
	}
	if (minutiaes2 != NULL)
	{
		//释放每个特征点的neibors内存
		for (int i = 0; i < minutCount2; i++)
		{
			if (minutiaes2[i].neibors != NULL)
			{
				delete[] minutiaes2[i].neibors;
				minutiaes2[i].neibors = NULL;
			}
		}
		delete[] minutiaes2;
		minutiaes2 = NULL;
	}

	//返回识别结果
	const float SIMILAR_THRED = 55.0f; // 百分制，55分以上认为匹配成功
	if (maxID < 0 || maxSimilar < SIMILAR_THRED)
	{
		sprintf(info, "识别失败.");
		return -12;
	}

	//无论是否保存中间结果，都返回匹配到的指纹库图像路径，用于右侧显示
	strcpy(outImgFile, maxSrc);
	
	if (bSaveImg)
	{
		CopyFile(ToWideChar(maxSrc), ToWideChar(stepImgFile12), false);//复制识别结果图像
	}

	sprintf(info, "识别成功. 识别结果：姓名 [%s]，目标指纹 [%s]，相似度 [%.2f]",
		maxName, maxSrc, maxSimilar);
	return 0;
}


void CFingerDlg::OnBnClickedBtnIdentify()
{
	//初始化操作结果信息
	char info[MAX_PATH] = { 0 };

	//选择图像（从采集器实时保存）
	char srcImgFile[MAX_PATH] = "capt.bmp";
	if (!m_bConnected)
	{
		MessageBox(_T("请先点击[启动]连接采集器，并放置手指后再识别。"), _T("提示"), MB_ICONWARNING);
		return;
	}
	
	UpdateStatusBar(_T("正在采集并识别指纹..."));
	
	try
	{
		CString capturePath = _T(".\\capt.bmp");
		m_zkfpEng.SaveBitmap(capturePath);
	}
	catch (...)
	{
		MessageBox(_T("从采集器保存指纹图像失败，请重新放置手指后再试。"), _T("提示"), MB_ICONWARNING);
		UpdateStatusBar(_T("采集失败 - 请重新放置手指"));
		return;
	}

	if (_access(srcImgFile, 0) != 0)
	{
		MessageBox(_T("未获取到指纹图像，请重新采集后再识别。"), _T("提示"), MB_ICONWARNING);
		UpdateStatusBar(_T("未获取到图像 - 请重新放置手指"));
		return;
	}

	//指纹识别
	bool bSaveImg = false;//是否保存中间结果图像
	char outImgFile[MAX_PATH] = { 0 };//识别结果图像文件名
	int ret = Identify(srcImgFile, outImgFile, info, bSaveImg);//指纹识别

	//显示操作结果信息
	m_staticInfo.SetWindowText(ToWideChar(info));

	//显示图像
	ShowImageInCtrl(m_picCtrl1, srcImgFile);//显示原始指纹图像
	if (ret == 0 && strlen(outImgFile) > 0 && _access(outImgFile, 0) == 0)
	{
		ShowImageInCtrl(m_picCtrl2, outImgFile);//显示识别结果图像
		SetResultStatus(1);  // 成功状态
		UpdateStatusBar(_T("识别成功"));
	}
	else
	{
		ShowBlankImage(m_picCtrl2);//识别失败或未生成结果图像则清空
		SetResultStatus(2);  // 失败状态
		UpdateStatusBar(_T("识别失败 - 未找到匹配指纹"));
	}
}

//=============================================================================
// 界面辅助函数
//=============================================================================

// 控件颜色处理 - 实现界面美化和结果文字颜色区分
HBRUSH CFingerDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
	HBRUSH hbr = CDialogEx::OnCtlColor(pDC, pWnd, nCtlColor);
	
	int nCtrlID = pWnd->GetDlgCtrlID();
	
	// 对话框背景 - 使用渐变背景，返回空画刷
	if (nCtlColor == CTLCOLOR_DLG)
	{
		return (HBRUSH)GetStockObject(NULL_BRUSH);
	}
	
	// 状态栏 - 深蓝色背景白色文字
	if (nCtrlID == IDC_STATIC_STATUSBAR)
	{
		pDC->SetTextColor(RGB(255, 255, 255));  // 白色文字
		pDC->SetBkColor(RGB(0, 90, 158));       // 深蓝背景
		return (HBRUSH)m_brushStatusBar.GetSafeHandle();
	}
	
	// 信息显示控件 - 根据状态显示不同颜色（保持不透明背景）
	if (nCtrlID == IDC_STATIC_INFO)
	{
		switch (m_nResultStatus)
		{
		case 1:  // 成功 - 绿色文字
			pDC->SetTextColor(RGB(0, 128, 0));
			pDC->SetBkColor(RGB(232, 255, 232));
			return (HBRUSH)m_brushSuccess.GetSafeHandle();
			
		case 2:  // 失败 - 红色文字
			pDC->SetTextColor(RGB(180, 0, 0));
			pDC->SetBkColor(RGB(255, 235, 235));
			return (HBRUSH)m_brushFailed.GetSafeHandle();
			
		default:  // 普通状态 - 浅灰背景深蓝文字
			pDC->SetTextColor(RGB(40, 70, 110));
			pDC->SetBkColor(RGB(200, 210, 225));
			return (HBRUSH)m_brushNormal.GetSafeHandle();
		}
	}
	
	// 图像标签 - 浅色文字透明背景
	if (nCtrlID == IDC_STATIC_IMG_LABEL1 || nCtrlID == IDC_STATIC_IMG_LABEL2)
	{
		pDC->SetTextColor(RGB(200, 220, 255));  // 浅蓝色文字
		pDC->SetBkMode(TRANSPARENT);
		return (HBRUSH)GetStockObject(NULL_BRUSH);
	}
	
	// 分组框 - 根据位置计算渐变背景色，让标题文字有背景
	if (nCtrlID == IDC_GROUP_REGISTER || nCtrlID == IDC_GROUP_IMAGE || nCtrlID == IDC_GROUP_DEVICE)
	{
		// 获取控件位置来计算对应的渐变色
		CRect rect;
		pWnd->GetWindowRect(&rect);
		ScreenToClient(&rect);
		
		CRect dlgRect;
		GetClientRect(&dlgRect);
		
		// 计算控件位置对应的渐变色
		float ratio = (float)rect.top / (float)dlgRect.Height();
		COLORREF clrTop = RGB(20, 35, 60);
		COLORREF clrBottom = RGB(120, 140, 170);
		
		int r = (int)(GetRValue(clrTop) + ratio * (GetRValue(clrBottom) - GetRValue(clrTop)));
		int g = (int)(GetGValue(clrTop) + ratio * (GetGValue(clrBottom) - GetGValue(clrTop)));
		int b = (int)(GetBValue(clrTop) + ratio * (GetBValue(clrBottom) - GetBValue(clrTop)));
		
		pDC->SetTextColor(RGB(180, 200, 230));  // 浅蓝色文字
		pDC->SetBkColor(RGB(r, g, b));          // 与渐变背景匹配的颜色
		pDC->SetBkMode(OPAQUE);                 // 不透明背景
		
		// 创建临时画刷（注意：这里简化处理，使用静态画刷）
		static CBrush brushGroup1, brushGroup2, brushGroup3;
		static bool bInit = false;
		if (!bInit)
		{
			brushGroup1.CreateSolidBrush(RGB(25, 42, 70));   // 登记人位置的颜色
			brushGroup2.CreateSolidBrush(RGB(35, 55, 85));   // 图像文件位置的颜色
			brushGroup3.CreateSolidBrush(RGB(55, 75, 105));  // 指纹采集器位置的颜色
			bInit = true;
		}
		
		if (nCtrlID == IDC_GROUP_REGISTER)
			return (HBRUSH)brushGroup1.GetSafeHandle();
		else if (nCtrlID == IDC_GROUP_IMAGE)
			return (HBRUSH)brushGroup2.GetSafeHandle();
		else
			return (HBRUSH)brushGroup3.GetSafeHandle();
	}
	
	// 其他静态控件（标签等）- 浅色文字透明背景
	if (nCtlColor == CTLCOLOR_STATIC)
	{
		pDC->SetTextColor(RGB(180, 200, 230));  // 浅蓝色文字（在深色背景上可见）
		pDC->SetBkMode(TRANSPARENT);
		return (HBRUSH)GetStockObject(NULL_BRUSH);
	}
	
	return hbr;
}

// 自绘按钮 - 实现科技风格按钮
void CFingerDlg::OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT lpDrawItemStruct)
{
	// 检查是否是按钮控件
	if (lpDrawItemStruct->CtlType != ODT_BUTTON)
	{
		CDialogEx::OnDrawItem(nIDCtl, lpDrawItemStruct);
		return;
	}
	
	CDC dc;
	dc.Attach(lpDrawItemStruct->hDC);
	CRect rect = lpDrawItemStruct->rcItem;
	UINT state = lpDrawItemStruct->itemState;
	
	// 获取按钮文字
	CString strText;
	GetDlgItem(nIDCtl)->GetWindowText(strText);
	
	// 定义颜色方案
	COLORREF clrBgNormal, clrBgHover, clrBgPressed, clrText, clrBorder;
	
	// 主要按钮（指纹采集器区域 + 图像文件区域） - 科技蓝
	if (nIDCtl == IDC_BTN_IDENTIFY || nIDCtl == IDC_BTN_REGISTER ||
		nIDCtl == IDC_BTN_MATCH_IMAGE || nIDCtl == IDC_BTN_ADD_IMAGE ||
		nIDCtl == IDC_BTN_CONNECT || nIDCtl == IDC_BTN_CAPTURE ||
		nIDCtl == IDC_BTN_DISCONNECT)
	{
		clrBgNormal = RGB(0, 120, 200);    // 科技蓝
		clrBgHover = RGB(0, 140, 220);     // 悬停时更亮
		clrBgPressed = RGB(0, 90, 160);    // 按下时更暗
		clrText = RGB(255, 255, 255);      // 白色文字
		clrBorder = RGB(0, 100, 180);      // 边框色
	}
	// 退出按钮 - 红色调
	else if (nIDCtl == IDC_BTN_EXIT)
	{
		clrBgNormal = RGB(200, 60, 60);    // 红色
		clrBgHover = RGB(220, 80, 80);
		clrBgPressed = RGB(160, 40, 40);
		clrText = RGB(255, 255, 255);
		clrBorder = RGB(160, 40, 40);
	}
	// 其他按钮 - 浅灰色
	else
	{
		clrBgNormal = RGB(248, 249, 252);  // 浅灰
		clrBgHover = RGB(230, 235, 245);   // 悬停时浅蓝
		clrBgPressed = RGB(210, 220, 235); // 按下时更深
		clrText = RGB(30, 60, 100);        // 深蓝文字
		clrBorder = RGB(180, 190, 210);    // 浅灰边框
	}
	
	// 根据状态选择背景色
	COLORREF clrBg;
	if (state & ODS_SELECTED)
		clrBg = clrBgPressed;
	else if (state & ODS_HOTLIGHT)
		clrBg = clrBgHover;
	else
		clrBg = clrBgNormal;
	
	// 绘制圆角矩形背景
	CBrush brushBg(clrBg);
	CPen penBorder(PS_SOLID, 1, clrBorder);
	CBrush* pOldBrush = dc.SelectObject(&brushBg);
	CPen* pOldPen = dc.SelectObject(&penBorder);
	
	dc.RoundRect(rect, CPoint(15, 15));  // 圆角矩形
	
	dc.SelectObject(pOldBrush);
	dc.SelectObject(pOldPen);
	
	// 绘制按钮文字
	dc.SetBkMode(TRANSPARENT);
	dc.SetTextColor(clrText);
	
	// 使用微软雅黑字体
	CFont font;
	font.CreateFont(25, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
		DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
		CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, _T("Microsoft YaHei UI"));
	CFont* pOldFont = dc.SelectObject(&font);
	
	// 按下时文字偏移
	if (state & ODS_SELECTED)
		rect.OffsetRect(1, 1);
	
	dc.DrawText(strText, rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
	
	dc.SelectObject(pOldFont);
	
	// 绘制焦点框
	if (state & ODS_FOCUS)
	{
		CRect focusRect = lpDrawItemStruct->rcItem;
		focusRect.DeflateRect(3, 3);
		dc.DrawFocusRect(focusRect);
	}
	
	dc.Detach();
}

// 更新状态栏
void CFingerDlg::UpdateStatusBar(LPCTSTR lpszStatus)
{
	if (m_staticStatusBar.GetSafeHwnd())
	{
		m_staticStatusBar.SetWindowText(lpszStatus);
	}
}

// 设置结果状态（影响文字颜色）
// nStatus: 0-普通，1-成功(绿色)，2-失败(红色)
void CFingerDlg::SetResultStatus(int nStatus)
{
	m_nResultStatus = nStatus;
	// 强制重绘信息控件以更新颜色
	m_staticInfo.Invalidate();
	m_staticInfo.UpdateWindow();
}

// 绘制渐变背景 - 从深蓝色渐变到浅蓝灰色
BOOL CFingerDlg::OnEraseBkgnd(CDC* pDC)
{
	CRect rect;
	GetClientRect(&rect);
	
	// 定义渐变颜色（从上到下：深蓝 -> 浅蓝灰）
	COLORREF clrTop = RGB(20, 35, 60);      // 顶部深蓝色
	COLORREF clrBottom = RGB(120, 140, 170); // 底部浅蓝灰色
	
	int nHeight = rect.Height();
	
	// 逐行绘制渐变
	for (int y = 0; y < nHeight; y++)
	{
		// 计算当前行的颜色（线性插值）
		float ratio = (float)y / (float)nHeight;
		
		int r = (int)(GetRValue(clrTop) + ratio * (GetRValue(clrBottom) - GetRValue(clrTop)));
		int g = (int)(GetGValue(clrTop) + ratio * (GetGValue(clrBottom) - GetGValue(clrTop)));
		int b = (int)(GetBValue(clrTop) + ratio * (GetBValue(clrBottom) - GetBValue(clrTop)));
		
		// 绘制一行
		CRect lineRect(0, y, rect.Width(), y + 1);
		pDC->FillSolidRect(&lineRect, RGB(r, g, b));
	}
	
	return TRUE;  // 返回TRUE表示已处理背景擦除
}

