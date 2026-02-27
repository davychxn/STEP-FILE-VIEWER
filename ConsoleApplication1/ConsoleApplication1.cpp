// ConsoleApplication1.cpp : OpenCASCADE STP file viewer with OpenGL rendering
//

// OpenGL and Windows headers
#include <windows.h>
#include <gl/GL.h>
#include <gl/GLU.h>

#include <iostream>
#include <algorithm>

// OpenCASCADE headers
#include <STEPControl_Reader.hxx>
#include <TopoDS_Shape.hxx>
#include <BRepMesh_IncrementalMesh.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Face.hxx>
#include <BRep_Tool.hxx>
#include <Poly_Triangulation.hxx>
#include <TopLoc_Location.hxx>
#include <gp_Pnt.hxx>
#include <Bnd_Box.hxx>
#include <BRepBndLib.hxx>



#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "glu32.lib")
#pragma comment(lib, "gdi32.lib")

// --- 核心基础库 (必须) ---
#pragma comment(lib, "TKernel.lib")
#pragma comment(lib, "TKMath.lib")
#pragma comment(lib, "TKBRep.lib")
#pragma comment(lib, "TKTopAlgo.lib")
#pragma comment(lib, "TKMesh.lib")
#pragma comment(lib, "TKG3d.lib")
#pragma comment(lib, "TKG2d.lib")
#pragma comment(lib, "TKBO.lib")
#pragma comment(lib, "TKPrim.lib")
#pragma comment(lib, "TKShHealing.lib")
#pragma comment(lib, "TKFeat.lib")
#pragma comment(lib, "TKFillet.lib")

// --- 数据交换库 (关键修复!) ---
#pragma comment(lib, "TKXSBase.lib")    // 基础交换接口
#pragma comment(lib, "TKDESTEP.lib")    // <--- 【核心】STEP 读写实现 (替代了旧的 TKSTEP 系列)
// #pragma comment(lib, "TKXSDRAWSTEP.lib") // <--- 不需要这个，除非你用 DRAW 命令

// --- 其他可选库 (根据需要) ---
// #pragma comment(lib, "TKIGES.lib")   // 如果有 IGES 需求
// #pragma comment(lib, "TKHLR.lib")    // 消隐线


// Global variables
HDC hDC = NULL;
HGLRC hRC = NULL;
HWND hWnd = NULL;
TopoDS_Shape g_Shape;
float g_RotationX = 30.0f;
float g_RotationY = 45.0f;
float g_Zoom = -50.0f;
POINT g_LastMousePos;
bool g_LeftMouseDown = false;
bool g_RightMouseDown = false;

// Function to load STP file using OpenCASCADE
bool LoadSTEPFile(const char* filename, TopoDS_Shape& shape)
{
    STEPControl_Reader reader;
    IFSelect_ReturnStatus status = reader.ReadFile(filename);

    if (status != IFSelect_RetDone)
    {
        std::cerr << "Error: Could not read STEP file!" << std::endl;
        return false;
    }

    // Transfer roots to shape
    Standard_Integer nbRoots = reader.TransferRoots();
    if (nbRoots == 0)
    {
        std::cerr << "Error: No shapes found in STEP file!" << std::endl;
        return false;
    }

    shape = reader.OneShape();
    std::cout << "STEP file loaded successfully! Roots transferred: " << nbRoots << std::endl;

    return true;
}

// Function to render the shape using OpenGL
void RenderShape(const TopoDS_Shape& shape)
{


    /*/ --- 测试代码：画一个红色小方块，不管模型是否存在 ---
    glPushMatrix();
    glLoadIdentity(); // 重置矩阵，确保在屏幕中心
    glTranslatef(0, 0, -5); // 放到眼前
    glColor3f(1, 0, 0); // 红色
    glBegin(GL_QUADS);
    glVertex3f(-0.5, -0.5, 0);
    glVertex3f(0.5, -0.5, 0);
    glVertex3f(0.5, 0.5, 0);
    glVertex3f(-0.5, 0.5, 0);
    glEnd();
    glPopMatrix();
    // --- 测试代码结束 ---*/









    if (shape.IsNull())
        return;

    // Triangulate the shape for rendering
    BRepMesh_IncrementalMesh mesh(shape, 0.1, Standard_False, 0.5, Standard_True);

    // Explore all faces in the shape
    for (TopExp_Explorer exp(shape, TopAbs_FACE); exp.More(); exp.Next())
    {
        TopoDS_Face face = TopoDS::Face(exp.Current());
        TopLoc_Location location;
        Handle(Poly_Triangulation) triangulation = BRep_Tool::Triangulation(face, location);

        if (triangulation.IsNull())
            continue;

        // Get transformation
        gp_Trsf transform = location.Transformation();

        // 1. 获取三角形数量 (替代 .Triangles().Lower()/Upper())
        Standard_Integer nbTriangles = triangulation->NbTriangles();

        // 2. 获取节点数量 (用于后续访问)
        Standard_Integer nbNodes = triangulation->NbNodes();


        // Get triangles
        // Deprecated: const Poly_Array1OfTriangle& triangles = triangulation->Triangles();
        //Standard_Integer lower = triangulation->Triangles().Lower();
        //Standard_Integer upper = triangulation->Triangles().Upper();

        glBegin(GL_TRIANGLES);

        for (Standard_Integer i = 1; i <= nbTriangles; i++) // OCCT 数组通常从 1 开始
        {
            // 3. 直接获取第 i 个三角形 (替代 .Triangles()(i))
            const Poly_Triangle& tri = triangulation->Triangle(i);

            Standard_Integer n1, n2, n3;
            tri.Get(n1, n2, n3);

            // 注意：确保索引有效 (防止坏网格导致崩溃)
            if (n1 < 1 || n1 > nbNodes || n2 < 1 || n2 > nbNodes || n3 < 1 || n3 > nbNodes)
                continue;

            // 4. 获取节点并应用变换
            // Node() 方法直接返回 gp_Pnt，然后应用变换
            gp_Pnt p1 = triangulation->Node(n1).Transformed(transform);
            gp_Pnt p2 = triangulation->Node(n2).Transformed(transform);
            gp_Pnt p3 = triangulation->Node(n3).Transformed(transform);

            // 5. 计算法线 (用于光照)
            gp_Vec v1(p1, p2);
            gp_Vec v2(p1, p3);
            gp_Vec normal = v1.Crossed(v2);

            if (normal.Magnitude() > 1e-10)
            {
                normal.Normalize();
                glNormal3d(normal.X(), normal.Y(), normal.Z());

                glVertex3d(p1.X(), p1.Y(), p1.Z());
                glVertex3d(p2.X(), p2.Y(), p2.Z());
                glVertex3d(p3.X(), p3.Y(), p3.Z());
            }
        }


        /*
        for (Standard_Integer i = lower; i <= upper; i++)
        {
            Standard_Integer n1, n2, n3;
            triangulation->Triangle(i).Get(n1, n2, n3);

            // Apply transformation and render triangle
            gp_Pnt p1 = triangulation->Node(n1).Transformed(transform);
            gp_Pnt p2 = triangulation->Node(n2).Transformed(transform);
            gp_Pnt p3 = triangulation->Node(n3).Transformed(transform);

            // Calculate normal for lighting
            gp_Vec v1(p1, p2);
            gp_Vec v2(p1, p3);
            gp_Vec normal = v1.Crossed(v2);
            if (normal.Magnitude() > 1e-10)
                normal.Normalize();

            glNormal3d(normal.X(), normal.Y(), normal.Z());
            glVertex3d(p1.X(), p1.Y(), p1.Z());
            glVertex3d(p2.X(), p2.Y(), p2.Z());
            glVertex3d(p3.X(), p3.Y(), p3.Z());
        }
        //*/
        glEnd();
    }
}

// Initialize OpenGL
void InitOpenGL()
{
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    // Set up lighting
    GLfloat lightPos[] = { 1.0f, 1.0f, 1.0f, 0.0f };
    GLfloat lightAmbient[] = { 0.2f, 0.2f, 0.2f, 1.0f };
    GLfloat lightDiffuse[] = { 0.8f, 0.8f, 0.8f, 1.0f };
    GLfloat lightSpecular[] = { 1.0f, 1.0f, 1.0f, 1.0f };

    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
    glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmbient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, lightSpecular);

    glClearColor(0.2f, 0.3f, 0.4f, 1.0f);
    glColor3f(0.7f, 0.7f, 0.8f);
}

// Render scene
void RenderScene()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    glTranslatef(0.0f, 0.0f, g_Zoom);
    glRotatef(g_RotationX, 1.0f, 0.0f, 0.0f);
    glRotatef(g_RotationY, 0.0f, 1.0f, 0.0f);

    RenderShape(g_Shape);

    SwapBuffers(hDC);
}

// Resize OpenGL viewport
void ResizeGLScene(int width, int height)
{
    if (height == 0) height = 1;

    glViewport(0, 0, width, height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    gluPerspective(45.0f, (GLfloat)width / (GLfloat)height, 0.1f, 20000.0f);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// Window procedure
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
        break;

    case WM_SIZE:
        ResizeGLScene(LOWORD(lParam), HIWORD(lParam));
        break;

    case WM_LBUTTONDOWN:
        g_LeftMouseDown = true;
        g_LastMousePos.x = LOWORD(lParam);
        g_LastMousePos.y = HIWORD(lParam);
        SetCapture(hWnd);
        break;

    case WM_RBUTTONDOWN:
        g_RightMouseDown = true;
        g_LastMousePos.x = LOWORD(lParam);
        g_LastMousePos.y = HIWORD(lParam);
        SetCapture(hWnd);
        break;

    case WM_LBUTTONUP:
        g_LeftMouseDown = false;
        if (!g_RightMouseDown)
            ReleaseCapture();
        break;

    case WM_RBUTTONUP:
        g_RightMouseDown = false;
        if (!g_LeftMouseDown)
            ReleaseCapture();
        break;

    case WM_MOUSEMOVE:
    {
        int x = LOWORD(lParam);
        int y = HIWORD(lParam);

        if (g_LeftMouseDown)
        {
            g_RotationY += (x - g_LastMousePos.x) * 0.5f;
            g_RotationX += (y - g_LastMousePos.y) * 0.5f;
            InvalidateRect(hWnd, NULL, FALSE);
        }
        else if (g_RightMouseDown)
        {
            g_Zoom += (y - g_LastMousePos.y) * 0.1f;
            InvalidateRect(hWnd, NULL, FALSE);
        }

        g_LastMousePos.x = x;
        g_LastMousePos.y = y;
    }
    break;

    case WM_MOUSEWHEEL:
    {
        short delta = GET_WHEEL_DELTA_WPARAM(wParam);
        g_Zoom += delta * 0.01f;
        InvalidateRect(hWnd, NULL, FALSE);
    }
    break;

    case WM_PAINT:
        RenderScene();
        ValidateRect(hWnd, NULL);
        break;

    case WM_DESTROY:
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

// Setup OpenGL context
bool SetupPixelFormat(HDC hDC)
{
    PIXELFORMATDESCRIPTOR pfd = {
        sizeof(PIXELFORMATDESCRIPTOR),
        1,
        PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER,
        PFD_TYPE_RGBA,
        24,
        0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0,
        32,
        0, 0,
        PFD_MAIN_PLANE,
        0, 0, 0, 0
    };

    int pixelFormat = ChoosePixelFormat(hDC, &pfd);
    if (pixelFormat == 0)
        return false;

    if (!SetPixelFormat(hDC, pixelFormat, &pfd))
        return false;

    return true;
}

int main()
{
    std::cout << "OpenCASCADE STEP File Viewer\n";
    std::cout << "============================\n\n";

    // Load the STEP file
    const char* stepFilePath = "F:\\davychen\\2026doc\\jobs\\20260227_szbj\\ConsoleApplication1\\assets\\1901-tj_asm.stp";
    std::cout << "Loading STEP file: " << stepFilePath << std::endl;

    if (!LoadSTEPFile(stepFilePath, g_Shape))
    {
        std::cerr << "Failed to load STEP file!" << std::endl;
        return 1;
    }

    // Calculate bounding box for camera positioning
    Bnd_Box bbox;
    BRepBndLib::Add(g_Shape, bbox);
    Standard_Real xmin, ymin, zmin, xmax, ymax, zmax;
    bbox.Get(xmin, ymin, zmin, xmax, ymax, zmax);
    Standard_Real maxDim = std::max<double>({ xmax - xmin, ymax - ymin, zmax - zmin });
    // Standard_Real maxDim = std::max(std::max(xmax - xmin, ymax - ymin), zmax - zmin);
    g_Zoom = (float)(-maxDim * 2.0f);

    std::cout << "Bounding Box: [" << xmin << ", " << ymin << ", " << zmin << "] to ["
        << xmax << ", " << ymax << ", " << zmax << "]" << std::endl;
    std::cout << "\nControls:\n";
    std::cout << "  Left Mouse Button: Rotate model\n";
    std::cout << "  Right Mouse Button: Zoom in/out\n";
    std::cout << "  Mouse Wheel: Zoom in/out\n\n";

    // Register window class
    WNDCLASSEX wcex = { 0 };
    wcex.cbSize = sizeof(WNDCLASSEX);
    wcex.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
    wcex.lpfnWndProc = WndProc;
    wcex.hInstance = GetModuleHandle(NULL);
    wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
    wcex.lpszClassName = L"OpenCASCADEViewer";

    RegisterClassEx(&wcex);

    // Create window
    hWnd = CreateWindowEx(0, L"OpenCASCADEViewer", L"OpenCASCADE STEP Viewer - OpenGL",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1024, 768,
        NULL, NULL, GetModuleHandle(NULL), NULL);

    if (!hWnd)
    {
        std::cerr << "Failed to create window!" << std::endl;
        return 1;
    }

    // Get device context
    hDC = GetDC(hWnd);

    // Setup pixel format
    if (!SetupPixelFormat(hDC))
    {
        std::cerr << "Failed to setup pixel format!" << std::endl;
        return 1;
    }

    // Create OpenGL rendering context
    hRC = wglCreateContext(hDC);
    wglMakeCurrent(hDC, hRC);

    // Initialize OpenGL
    InitOpenGL();

    // Show window
    ShowWindow(hWnd, SW_SHOW);
    UpdateWindow(hWnd);

    // Message loop
    MSG msg = { 0 };
    while (GetMessage(&msg, NULL, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);

        //std::cout << "Running... " << std::endl;
    }

    // Cleanup
    wglMakeCurrent(NULL, NULL);
    wglDeleteContext(hRC);
    ReleaseDC(hWnd, hDC);

    return (int)msg.wParam;
}
