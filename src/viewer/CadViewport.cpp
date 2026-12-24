#include "viewer/CadViewport.h"
#include "app/ThemeManager.h"
#include "theme/Tokens.h"

#include <vtkActor.h>
#include <vtkCamera.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkNew.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkRenderer.h>
#include <vtkRenderWindowInteractor.h>

// OCCT：创建模型、三角化、读取网格
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepMesh_IncrementalMesh.hxx>
#include <BRep_Tool.hxx>
#include <BRepGProp.hxx>
#include <GProp_GProps.hxx>
#include <Poly_Triangulation.hxx>
#include <Poly_Triangle.hxx>
#include <TopExp_Explorer.hxx>
#include <TopLoc_Location.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Shape.hxx>
#include <TopAbs_Orientation.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <gp_Pnt.hxx>

// VTK：接收三角网格
#include <vtkCellArray.h>
#include <vtkPoints.h>
#include <vtkPolyData.h>
#include <vtkSmartPointer.h>

#include <QDebug>
#include <utility>

namespace minicad {
    namespace {

        // 将 OCCT 模型的各个面转换成 VTK 三角网格
        vtkSmartPointer<vtkPolyData> shapeToPolyData(
            const TopoDS_Shape& shape)
        {
            // OCCT 对几何模型进行三角化
            BRepMesh_IncrementalMesh mesher(
                shape, 0.1, false, 0.5, false);

            if (!mesher.IsDone()) {
                qCritical() << "OCCT meshing failed.";
                return nullptr;
            }

            vtkNew<vtkPoints> points;
            points->SetDataTypeToDouble();

            vtkNew<vtkCellArray> triangles;

            // 遍历模型中的每一个面
            for (TopExp_Explorer explorer(shape, TopAbs_FACE);
                explorer.More();
                explorer.Next()) {

                const TopoDS_Face face =
                    TopoDS::Face(explorer.Current());

                TopLoc_Location location;

                const auto mesh =
                    BRep_Tool::Triangulation(face, location);

                if (mesh.IsNull()) {
                    qCritical() << "A face has no triangulation.";
                    return nullptr;
                }

                // 每个面的节点在 VTK 点数组中的起始位置
                const vtkIdType offset =
                    points->GetNumberOfPoints();

                // OCCT 节点坐标需要应用该面的定位变换
                for (int i = 1; i <= mesh->NbNodes(); ++i) {
                    const gp_Pnt point =
                        mesh->Node(i).Transformed(
                            location.Transformation());

                    points->InsertNextPoint(
                        point.X(), point.Y(), point.Z());
                }

                for (int i = 1; i <= mesh->NbTriangles(); ++i) {
                    int a, b, c;
                    mesh->Triangle(i).Get(a, b, c);

                    // 反向面的三角形需要调整顶点顺序
                    if (face.Orientation() == TopAbs_REVERSED)
                        std::swap(b, c);

                    // OCCT 索引从 1 开始，VTK 索引从 0 开始
                    const vtkIdType ids[3] = {
                        offset + a - 1,
                        offset + b - 1,
                        offset + c - 1
                    };

                    triangles->InsertNextCell(3, ids);
                }
            }

            auto result = vtkSmartPointer<vtkPolyData>::New();
            result->SetPoints(points.GetPointer());
            result->SetPolys(triangles.GetPointer());

            return result;
        }

    } // namespace
CadViewport::CadViewport(QWidget* parent)
    : QVTKOpenGLNativeWidget(parent)
{
    setObjectName("CadViewport");
    setFocusPolicy(Qt::StrongFocus);

    // Qt 管理 OpenGL 环境，VTK 使用通用渲染窗口
    vtkNew<vtkGenericOpenGLRenderWindow> window;
    window->SetMultiSamples(0);
    setRenderWindow(window.GetPointer());

    // 渲染器：管理背景、模型和摄像机
    vtkNew<vtkRenderer> renderer;
    renderer->SetBackground(0.08, 0.09, 0.11);
    window->AddRenderer(renderer.GetPointer());

    // OCCT 创建长方体：80 × 60 × 40，中心位于世界原点
    BRepPrimAPI_MakeBox builder(
        gp_Pnt(-40.0, -30.0, -20.0),
        80.0, 60.0, 40.0);

    const TopoDS_Shape shape = builder.Shape();

    // 将 OCCT 模型转换成 VTK 网格
    auto polyData = shapeToPolyData(shape);

    if (!polyData || polyData->GetNumberOfPolys() == 0) {
        qCritical() << "OCCT to VTK conversion failed.";
        return;
    }

    // 由 OCCT 计算体积，辅助验证
    GProp_GProps properties;
    BRepGProp::VolumeProperties(shape, properties);

    qInfo() << "OCCT box volume:" << properties.Mass();
    qInfo() << "VTK triangle count:"
        << polyData->GetNumberOfPolys();

    // VTK 显示 OCCT 生成的网格
    vtkNew<vtkPolyDataMapper> mapper;
    mapper->SetInputData(polyData.GetPointer());

    // 可显示的模型
    vtkNew<vtkActor> actor;
    actor->SetMapper(mapper.GetPointer());

    actor->GetProperty()->SetColor(0.35, 0.65, 0.85);
    actor->GetProperty()->EdgeVisibilityOn();
    actor->GetProperty()->SetEdgeColor(0.15, 0.17, 0.20);

    renderer->AddActor(actor.GetPointer());

    // 初始视角：Z 轴向上，从斜上方观察
    auto* camera = renderer->GetActiveCamera();
    camera->SetPosition(1.0, 1.0, 1.0);
    camera->SetFocalPoint(0.0, 0.0, 0.0);
    camera->SetViewUp(0.0, 0.0, 1.0);

    renderer->ResetCamera();
    renderer->ResetCameraClippingRange();

    // 先使用 VTK 默认的轨迹球交互
    vtkNew<vtkInteractorStyleTrackballCamera> style;
    window->GetInteractor()->SetInteractorStyle(
        style.GetPointer());

    // 读取当前主题，更新三维区域的颜色
    auto applyTheme = [
        this,
        renderer = vtkSmartPointer<vtkRenderer>(renderer.GetPointer()),
        actor = vtkSmartPointer<vtkActor>(actor.GetPointer())
    ](fabricad::theme::Theme theme) {
            using namespace fabricad::theme;

            const QColor top = color(Tok::VpBgTop, theme);
            const QColor bottom = color(Tok::VpBgBottom, theme);
            const QColor body = color(Tok::BodyDefault, theme);
            const QColor edge = color(Tok::BodyEdge, theme);

            // VTK 的 Background 是下方颜色，Background2 是上方颜色
            renderer->SetBackground(
                bottom.redF(), bottom.greenF(), bottom.blueF());

            renderer->SetBackground2(
                top.redF(), top.greenF(), top.blueF());

            renderer->GradientBackgroundOn();

            actor->GetProperty()->SetColor(
                body.redF(), body.greenF(), body.blueF());

            actor->GetProperty()->SetEdgeColor(
                edge.redF(), edge.greenF(), edge.blueF());

            // 窗口已显示时，让 VTK 重新生成画面
            if (isValid() && renderWindow()) {
                renderWindow()->Render();
            }

            update();
        };

    // 切换深色、浅色主题时，同步更新三维区域
    connect(
        &fabricad::app::ThemeManager::instance(),
        &fabricad::app::ThemeManager::themeChanged,
        this,
        applyTheme);

    // 启动时也应用一次，避免启动后仍显示旧颜色
    applyTheme(fabricad::app::ThemeManager::instance().theme());
}

} // namespace minicad