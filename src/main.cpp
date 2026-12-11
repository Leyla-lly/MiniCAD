#include <QAction>
#include <QApplication>
#include <QInputDialog>
#include <QMainWindow>
#include <QMessageBox>
#include <QSurfaceFormat>
#include <QStatusBar>
#include "MiniCadToolbar.h"
#include <QDockWidget>
#include <QTreeWidget>
#include <QHeaderView>
#include <QIcon>
#include <QLabel>
#include <QStringList>
#include <QPlainTextEdit>
#include <QStackedWidget>
#include <QToolButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QButtonGroup>
#include <vtkCamera.h>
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

    // FabriCAD-style grouped toolbar; keep the existing VTK central widget.
    auto* toolbar = new MiniCadToolbar(&window);
    window.setMenuWidget(toolbar);
    QAction* createBoxAction = toolbar->createBox;

    // Navigator pages share one dock area.
    auto* dock = new QDockWidget(QStringLiteral("导航器"), &window);
    dock->setObjectName("NavigatorDock");
    dock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    auto* navigator = new QWidget(dock);
    auto* navLayout = new QHBoxLayout(navigator);
    navLayout->setContentsMargins(0, 0, 0, 0);
    navLayout->setSpacing(2);
    auto* rail = new QVBoxLayout;
    auto* pages = new QStackedWidget(navigator);
    auto* tree = new QTreeWidget;
    tree->setHeaderLabel(QStringLiteral("模型"));
    auto* root = new QTreeWidgetItem(tree, {QStringLiteral("MiniCAD 文档")});
    auto* boxItem = new QTreeWidgetItem(root, {QStringLiteral("长方体 (80 × 60 × 40)")});
    boxItem->setIcon(0, QIcon(":/minicad/icons/part-box.svg"));
    boxItem->setFlags(boxItem->flags() | Qt::ItemIsUserCheckable);
    boxItem->setCheckState(0, Qt::Checked);
    tree->expandAll();
    auto* properties = new QLabel(QStringLiteral("当前模型：长方体\n长度：80\n宽度：60\n高度：40"));
    properties->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    properties->setMargin(12);
    auto* log = new QPlainTextEdit;
    log->setReadOnly(true);
    log->appendPlainText(QStringLiteral("MiniCAD 已启动"));
    pages->addWidget(tree);
    pages->addWidget(properties);
    pages->addWidget(log);
    auto* navButtons = new QButtonGroup(navigator);
    navButtons->setExclusive(true);
    const QStringList titles = {QStringLiteral("模型"), QStringLiteral("属性"), QStringLiteral("日志")};
    for (int i = 0; i < titles.size(); ++i) {
        auto* button = new QToolButton(navigator);
        button->setText(titles[i]);
        button->setCheckable(true);
        button->setMinimumSize(44, 44);
        navButtons->addButton(button, i);
        rail->addWidget(button);
        QObject::connect(button, &QToolButton::clicked, pages, [pages, i] {
            pages->setCurrentIndex(i);
        });
        if (i == 0) button->setChecked(true);
    }
    rail->addStretch();
    navLayout->addLayout(rail);
    navLayout->addWidget(pages, 1);
    dock->setWidget(navigator);
    window.addDockWidget(Qt::LeftDockWidgetArea, dock);
    window.resizeDocks({dock}, {280}, Qt::Horizontal);
    QObject::connect(tree, &QTreeWidget::itemChanged, &window,
        [&, boxItem](QTreeWidgetItem* item, int column) {
            if (item != boxItem || column != 0) return;
            actor->SetVisibility(item->checkState(0) == Qt::Checked);
            renderWindow->Render();
        });
    QObject::connect(toolbar->fitView, &QAction::triggered, &window, [&] {
        renderer->ResetCamera();
        renderWindow->Render();
    });
    QObject::connect(toolbar->isoView, &QAction::triggered, &window, [&] {
        auto* camera = renderer->GetActiveCamera();
        camera->SetFocalPoint(40, 30, 20);
        camera->SetPosition(140, 130, 120);
        camera->SetViewUp(0, 0, 1);
        camera->ParallelProjectionOn();
        renderer->ResetCamera();
        renderWindow->Render();
    });
    QObject::connect(toolbar->wireframe, &QAction::triggered, &window, [&] {
        // Use OCCT edge output, not VTK triangle edges.
        displayFilter->SetDisplayMode(DM_Wireframe);
        renderWindow->Render();
    });
    QObject::connect(toolbar->shaded, &QAction::triggered, &window, [&] {
        displayFilter->SetDisplayMode(DM_Shading);
        displayFilter->SetFaceBoundaryDraw(false);
        renderWindow->Render();
    });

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

            boxItem->setText(0, QString("长方体 (%1 × %2 × %3)")
                .arg(length).arg(width).arg(height));
            properties->setText(QString("当前模型：长方体\n长度：%1\n宽度：%2\n高度：%3")
                .arg(length).arg(width).arg(height));
            log->appendPlainText(QString("更新长方体：%1 × %2 × %3")
                .arg(length).arg(width).arg(height));

            window.statusBar()->showMessage(
                QString("已创建长方体：%1 × %2 × %3")
                .arg(length).arg(width).arg(height));
        });

    window.resize(1280, 800);
    window.show();
    renderWindow->Render();

    return app.exec();
}
