#include <QAction>
#include <QApplication>
#include <QInputDialog>
#include <QMainWindow>
#include <QMessageBox>
#include <QSurfaceFormat>
#include <QStatusBar>
#include <QToolBar>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>

#include <QVTKOpenGLNativeWidget.h>

#include <BRepPrimAPI_MakeBox.hxx>
#include <IVtkOCC_Shape.hxx>
#include <IVtk_Types.hxx>
#include <IVtkTools_DisplayModeFilter.hxx>
#include <IVtkTools_ShapeDataSource.hxx>
#include <TopoDS_Shape.hxx>

#include <vtkActor.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkRenderer.h>
#include <vtkSmartPointer.h>

int main(int argc, char* argv[])
{
    QSurfaceFormat::setDefaultFormat(
        QVTKOpenGLNativeWidget::defaultFormat());

    QApplication app(argc, argv);

    QMainWindow window;
    window.setWindowTitle("MiniCAD");

    // 创建 VTK 视口，并放到 Qt 主窗口中央
    auto* vtkWidget = new QVTKOpenGLNativeWidget(&window);
    window.setCentralWidget(vtkWidget);

    auto renderWindow =
        vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New();

    auto renderer = vtkSmartPointer<vtkRenderer>::New();
    renderer->SetBackground(0.12, 0.16, 0.24);

    renderWindow->AddRenderer(renderer);
    vtkWidget->setRenderWindow(renderWindow);

    // 创建 OCCT 长方体，并通过 VIS 数据源接入 VTK
    auto shapeSource =
        vtkSmartPointer<IVtkTools_ShapeDataSource>::New();

    TopoDS_Shape initialBox =
        BRepPrimAPI_MakeBox(80.0, 60.0, 40.0).Shape();

    IVtkOCC_Shape::Handle initialOccShape =
        new IVtkOCC_Shape(initialBox);
    shapeSource->SetShape(initialOccShape);

    // 选择着色面显示，隐藏面上的网格边界线
    auto displayFilter =
        vtkSmartPointer<IVtkTools_DisplayModeFilter>::New();

    displayFilter->AddInputConnection(shapeSource->GetOutputPort());
    displayFilter->SetDisplayMode(DM_Shading);
    displayFilter->SetFaceBoundaryDraw(false);

    auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    mapper->SetInputConnection(displayFilter->GetOutputPort());
    mapper->ScalarVisibilityOff();

    auto actor = vtkSmartPointer<vtkActor>::New();
    actor->SetMapper(mapper);
    actor->GetProperty()->SetColor(0.78, 0.68, 0.48);

    renderer->AddActor(actor);
    renderer->ResetCamera();

    // 创建工具栏按钮
    QToolBar* toolbar = window.addToolBar("建模");
    QAction* createBoxAction = toolbar->addAction("创建长方体");

    QObject::connect(
        createBoxAction,
        &QAction::triggered,
        &window,
        [&]()
        {
            QDialog dialog(&window);
            dialog.setWindowTitle("长方体参数");
            dialog.setMinimumWidth(320);

            QFormLayout formLayout(&dialog);

            QDoubleSpinBox lengthInput;
            QDoubleSpinBox widthInput;
            QDoubleSpinBox heightInput;

            for (QDoubleSpinBox* input :
                { &lengthInput, &widthInput, &heightInput })
            {
                input->setRange(0.1, 100000.0);
                input->setDecimals(2);
                input->setSingleStep(1.0);
            }

            lengthInput.setValue(80.0);
            widthInput.setValue(60.0);
            heightInput.setValue(40.0);

            formLayout.addRow("长度：", &lengthInput);
            formLayout.addRow("宽度：", &widthInput);
            formLayout.addRow("高度：", &heightInput);

            QDialogButtonBox buttons(
                QDialogButtonBox::Ok | QDialogButtonBox::Cancel,
                &dialog);

            formLayout.addRow(&buttons);

            QObject::connect(
                &buttons, &QDialogButtonBox::accepted,
                &dialog, &QDialog::accept);

            QObject::connect(
                &buttons, &QDialogButtonBox::rejected,
                &dialog, &QDialog::reject);

            if (dialog.exec() != QDialog::Accepted)
                return;

            const double length = lengthInput.value();
            const double width = widthInput.value();
            const double height = heightInput.value();

            // 用新尺寸重新创建 OCCT 几何体
            TopoDS_Shape newBox =
                BRepPrimAPI_MakeBox(length, width, height).Shape();

            IVtkOCC_Shape::Handle newOccShape =
                new IVtkOCC_Shape(newBox);

            // 更新 VTK 数据源和视图
            shapeSource->SetShape(newOccShape);
            renderer->ResetCamera();
            renderWindow->Render();

            window.statusBar()->showMessage(
                QString("已创建长方体：%1 × %2 × %3")
                .arg(length).arg(width).arg(height));
        });

    window.resize(1000, 700);
    window.show();
    renderWindow->Render();

    return app.exec();
}