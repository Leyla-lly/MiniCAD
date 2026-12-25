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
#include <cmath>
#include <vector>
#include <Precision.hxx>
#include <Standard_Failure.hxx>
#include <TopExp.hxx>
#include <TopTools_IndexedMapOfShape.hxx>
#include <TopoDS_Vertex.hxx>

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
// 保存原始实体和显示对象，切换主题时不重建几何。
struct CadViewport::Scene {
    struct Body {
        TopoDS_Shape shape;
        vtkSmartPointer<vtkActor> faces;
        vtkSmartPointer<vtkActor> edges;
    };
    vtkNew<vtkRenderer> renderer;
    std::vector<Body> bodies;
};
CadViewport::~CadViewport() = default;

CadViewport::CadViewport(QWidget* parent)
    : QVTKOpenGLNativeWidget(parent), scene_(std::make_unique<Scene>())
{
    setObjectName("CadViewport");
    setFocusPolicy(Qt::StrongFocus);
    vtkNew<vtkGenericOpenGLRenderWindow> window;
    window->SetMultiSamples(0);
    setRenderWindow(window.GetPointer());
    window->AddRenderer(scene_->renderer.GetPointer());
    auto* camera=scene_->renderer->GetActiveCamera();
    camera->SetPosition(1,1,1);
    camera->SetFocalPoint(0,0,0);
    camera->SetViewUp(0,0,1);
    vtkNew<vtkInteractorStyleTrackballCamera> style;
    window->GetInteractor()->SetInteractorStyle(style.GetPointer());
    connect(&fabricad::app::ThemeManager::instance(),
            &fabricad::app::ThemeManager::themeChanged,this,[this]{refreshColors();});
    refreshColors();
}

void CadViewport::refreshColors()
{
    using namespace fabricad::theme;
    const QColor top=color(Tok::VpBgTop), bottom=color(Tok::VpBgBottom);
    scene_->renderer->SetBackground(bottom.redF(),bottom.greenF(),bottom.blueF());
    scene_->renderer->SetBackground2(top.redF(),top.greenF(),top.blueF());
    scene_->renderer->GradientBackgroundOn();
    const QColor face=color(Tok::BodyDefault), edge=color(Tok::BodyEdge);
    for (const auto& body : scene_->bodies) {
        body.faces->GetProperty()->SetColor(face.redF(),face.greenF(),face.blueF());
        body.edges->GetProperty()->SetColor(edge.redF(),edge.greenF(),edge.blueF());
    }
    if(isValid() && renderWindow()) renderWindow()->Render();
    update();
}

// 长方体的边都是直线。只绘制 12 条拓扑边，避免三角网格对角线。
static vtkSmartPointer<vtkPolyData> boxEdges(const TopoDS_Shape& shape)
{
    TopTools_IndexedMapOfShape edges;
    TopExp::MapShapes(shape,TopAbs_EDGE,edges);
    vtkNew<vtkPoints> points;
    points->SetDataTypeToDouble();
    vtkNew<vtkCellArray> lines;
    for (int i=1;i<=edges.Extent();++i) {
        TopoDS_Vertex first,last;
        TopExp::Vertices(TopoDS::Edge(edges(i)),first,last);
        const auto a=BRep_Tool::Pnt(first), b=BRep_Tool::Pnt(last);
        vtkIdType ids[2]={points->InsertNextPoint(a.X(),a.Y(),a.Z()),
                         points->InsertNextPoint(b.X(),b.Y(),b.Z())};
        lines->InsertNextCell(2,ids);
    }
    auto data=vtkSmartPointer<vtkPolyData>::New();
    data->SetPoints(points);
    data->SetLines(lines);
    return data;
}

static vtkSmartPointer<vtkActor> makeActor(vtkPolyData* data)
{
    vtkNew<vtkPolyDataMapper> mapper;
    mapper->SetInputData(data);
    auto actor=vtkSmartPointer<vtkActor>::New();
    actor->SetMapper(mapper);
    return actor;
}

QString CadViewport::createBox(double length,double width,double height)
{
    for(double d : {length,width,height})
        if(!std::isfinite(d) || d<=Precision::Confusion())
            return "尺寸过小，请输入大于 0.0000001 mm 的数值。";
    try {
        BRepPrimAPI_MakeBox builder(gp_Pnt(0,0,0),length,width,height);
        builder.Build();
        if(!builder.IsDone()) return "长方体创建失败，请检查尺寸。";
        const TopoDS_Shape shape=builder.Shape();
        auto mesh=shapeToPolyData(shape);
        if(!mesh || !mesh->GetNumberOfPolys()) return "实体网格生成失败，请调整尺寸。";
        auto faces=makeActor(mesh);
        auto edges=makeActor(boxEdges(shape));
        faces->GetMapper()->SetResolveCoincidentTopologyToPolygonOffset();
        faces->GetMapper()->SetRelativeCoincidentTopologyPolygonOffsetParameters(1,1);
        edges->GetProperty()->LightingOff();
        edges->GetProperty()->SetLineWidth(1.3f);
        edges->PickableOff();
        // 只有构造和转换都成功后才将实体加入场景。
        scene_->bodies.push_back({shape,faces,edges});
        scene_->renderer->AddActor(faces);
        scene_->renderer->AddActor(edges);
        scene_->renderer->ResetCamera();
        scene_->renderer->ResetCameraClippingRange();
        refreshColors();
        return {};
    } catch(const Standard_Failure& e) {
        qWarning()<<"OCCT:"<<e.GetMessageString();
        return "建模失败，请检查长宽高后重试。";
    }
}
} // namespace minicad
