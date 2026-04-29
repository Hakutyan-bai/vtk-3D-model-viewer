#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QColor>
#include <QList>
#include <QMainWindow>
#include <QString>
#include <QVector>

#include <QVTKRenderWidget.h>

#include <vtkABINamespace.h>
#include <vtkSmartPointer.h>

class QLabel;
class QComboBox;
class QDragEnterEvent;
class QDropEvent;
class QEvent;
class QPoint;
class QPushButton;
class QShowEvent;
class QSlider;
class QWidget;
class QFrame;

namespace Ui
{
class MainWindow;
}

VTK_ABI_NAMESPACE_BEGIN
class vtkActor;
class vtkBoxRepresentation;
class vtkBoxWidget2;
class vtkCallbackCommand;
class vtkGenericOpenGLRenderWindow;
class vtkObject;
class vtkOrientationMarkerWidget;
class vtkPlane;
class vtkPolyData;
class vtkPolyDataMapper;
class vtkRenderer;
VTK_ABI_NAMESPACE_END

class MainWindow : public QMainWindow
{
  Q_OBJECT

public:
  explicit MainWindow(QWidget* parent = nullptr);
  ~MainWindow() override;
  bool loadModelFromPath(const QString& filePath);

protected:
  void dragEnterEvent(QDragEnterEvent* event) override;
  void dropEvent(QDropEvent* event) override;
  bool eventFilter(QObject* watched, QEvent* event) override;
  void showEvent(QShowEvent* event) override;

private slots:
  void openModel();
  void resetCamera();
  void setSurfaceMode();
  void setWireframeMode();
  void changeBackgroundPreset(int index);
  void chooseModelColor();
  void changeModelOpacity(int value);
  void changeLightIntensity(int value);
  void changeHighlight(int value);
  void resetMaterialAppearance();
  void centerModel();
  void normalizeModel();
  void alignModelToAxes();
  void resetModelEdits();
  void toggleBounds(bool checked);
  void toggleNormals(bool checked);
  void toggleOpenEdges(bool checked);
  void toggleNonManifold(bool checked);
  void toggleEdgeOverlay(bool checked);
  void toggleOrthographic(bool checked);
  void toggleSmoothing(bool checked);
  void toggleExplode(bool checked);
  void changeExplodeAmount(int value);
  void togglePickMode(bool checked);
  void toggleMeasureMode(bool checked);
  void clearMeasurement();
  void toggleClipPlane(bool checked);
  void changeClipPlaneAxis(int index);
  void changeClipPlanePosition(int value);
  void toggleBoxClip(bool checked);

private:
  enum class ToolMode
  {
    Navigate,
    PickPoint,
    MeasureDistance
  };

  struct ModelMetrics
  {
    qint64 points = 0;
    qint64 polys = 0;
    qint64 openEdges = 0;
    qint64 nonManifoldEdges = 0;
    double bounds[6] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 };
    double size[3] = { 0.0, 0.0, 0.0 };
    double center[3] = { 0.0, 0.0, 0.0 };
    double surfaceArea = 0.0;
    double volume = 0.0;
  };

  void initializeUi();
  void initializeViewer();
  void initializeMaterialControls();
  void initializeInspectorExtensions();
  void initializeVisualizationControls();
  void initializeAnalysisControls();
  void registerModelControl(QWidget* widget);
  void updateEmptyState(bool hasModel);
  void updateModelInfo(vtkPolyData* mesh, const QString& filePath);
  void updateMetrics(vtkPolyData* mesh);
  bool loadModel(const QString& filePath);
  bool loadMeshFromFile(const QString& filePath,
                        vtkPolyData* output,
                        QString* formatLabel,
                        QString* errorMessage);
  void rebuildScene(bool resetCamera);
  void refreshOverlayActors();
  void refreshExplodedView();
  void clearExplodedActors();
  void clearTransientActors();
  void updateMeasurementUi();
  void updateClipPlane();
  void updateMapperClipping();
  void renderIfSceneReady();
  void applyClippingToMapper(vtkPolyDataMapper* targetMapper);
  void updateBoxClipFromWidget();
  void ensureBoxClipPlacement();
  void applyTransformToEditableMesh(const double matrix[16], const QString& statusMessage);
  void applyMaterial();
  void applyMaterialToActor(vtkActor* targetActor);
  void updateMaterialUi();
  void setModelControlsEnabled(bool enabled);
  void applyPresetColor(const QColor& color, const QString& presetName);
  void setBackgroundGradient(double r1, double g1, double b1,
                             double r2, double g2, double b2);
  void showStatus(const QString& message);
  bool hasLoadedModel() const;
  void setToolMode(ToolMode mode);
  bool handleViewportClick(const QPoint& pos);
  void updatePickedPoint(const double point[3]);
  void appendMeasurementPoint(const double point[3]);
  void setLabelValue(QLabel* label, const QString& text);
  double currentModelDiagonal() const;
  static void onBoxWidgetInteraction(vtkObject* caller,
                                     unsigned long eventId,
                                     void* clientData,
                                     void* callData);

  Ui::MainWindow* ui;
  QVTKRenderWidget* vtkWidget;
  QLabel* emptyStateLabel;
  QPushButton* modelInfoToggleButton;
  QPushButton* colorButton;
  QPushButton* resetMaterialButton;
  QPushButton* surfaceModeButton;
  QPushButton* wireframeModeButton;
  QSlider* opacitySlider;
  QLabel* opacityValueLabel;
  QSlider* lightIntensitySlider;
  QLabel* lightIntensityValueLabel;
  QSlider* highlightSlider;
  QLabel* highlightValueLabel;
  QFrame* colorPreview;
  QList<QPushButton*> colorPresetButtons;
  QList<QWidget*> modelBoundControls;

  QLabel* surfaceAreaValueLabel;
  QLabel* volumeValueLabel;
  QLabel* centerValueLabel;
  QLabel* sizeValueLabel;
  QLabel* openEdgesValueLabel;
  QLabel* nonManifoldValueLabel;
  QLabel* pickedPointValueLabel;
  QLabel* measureDistanceValueLabel;

  QPushButton* boundsButton;
  QPushButton* normalsButton;
  QPushButton* openEdgesButton;
  QPushButton* nonManifoldButton;
  QPushButton* edgeOverlayButton;
  QPushButton* orthographicButton;
  QPushButton* smoothingButton;
  QPushButton* explodeButton;
  QSlider* explodeSlider;
  QPushButton* centerButton;
  QPushButton* normalizeButton;
  QPushButton* alignAxesButton;
  QPushButton* resetModelButton;

  QPushButton* pickButton;
  QPushButton* measureButton;
  QPushButton* clearMeasureButton;
  QPushButton* clipPlaneButton;
  QComboBox* clipAxisCombo;
  QSlider* clipPlaneSlider;
  QPushButton* boxClipButton;

  vtkSmartPointer<vtkGenericOpenGLRenderWindow> renderWindow;
  vtkSmartPointer<vtkRenderer> renderer;
  vtkSmartPointer<vtkPolyDataMapper> mapper;
  vtkSmartPointer<vtkActor> actor;
  vtkSmartPointer<vtkOrientationMarkerWidget> orientationMarker;
  vtkSmartPointer<vtkPolyData> originalMesh;
  vtkSmartPointer<vtkPolyData> editableMesh;
  vtkSmartPointer<vtkPolyData> displayMesh;

  vtkSmartPointer<vtkPolyDataMapper> boundsMapper;
  vtkSmartPointer<vtkActor> boundsActor;
  vtkSmartPointer<vtkPolyDataMapper> openEdgesMapper;
  vtkSmartPointer<vtkActor> openEdgesActor;
  vtkSmartPointer<vtkPolyDataMapper> nonManifoldMapper;
  vtkSmartPointer<vtkActor> nonManifoldActor;
  vtkSmartPointer<vtkPolyDataMapper> normalsMapper;
  vtkSmartPointer<vtkActor> normalsActor;
  vtkSmartPointer<vtkPolyDataMapper> pickedPointMapper;
  vtkSmartPointer<vtkActor> pickedPointActor;
  vtkSmartPointer<vtkPolyDataMapper> measureLineMapper;
  vtkSmartPointer<vtkActor> measureLineActor;
  vtkSmartPointer<vtkPolyDataMapper> measurePointMapperA;
  vtkSmartPointer<vtkActor> measurePointActorA;
  vtkSmartPointer<vtkPolyDataMapper> measurePointMapperB;
  vtkSmartPointer<vtkActor> measurePointActorB;

  vtkSmartPointer<vtkPlane> clipPlane;
  vtkSmartPointer<vtkBoxWidget2> boxWidget;
  vtkSmartPointer<vtkBoxRepresentation> boxRepresentation;
  vtkSmartPointer<vtkCallbackCommand> boxWidgetCallback;

  QVector<vtkSmartPointer<vtkActor>> explodedActors;

  QString currentFilePath;
  QString currentFormatLabel;
  QColor currentModelColor;
  int currentOpacityPercent;
  int currentLightIntensityPercent;
  int currentHighlightPercent;
  int currentBackgroundPreset = 0;
  int clipPlaneAxis = 0;
  int clipPlanePosition = 0;
  int explodeAmountPercent = 0;
  bool wireframeMode = false;
  bool boundsVisible = false;
  bool normalsVisible = false;
  bool openEdgesVisible = false;
  bool nonManifoldVisible = false;
  bool edgeOverlayVisible = false;
  bool orthographicProjection = false;
  bool smoothingEnabled = false;
  bool explodeEnabled = false;
  bool clipPlaneEnabled = false;
  bool boxClipEnabled = false;
  bool modelInfoExpanded = true;
  bool viewerInitialized = false;
  ToolMode toolMode = ToolMode::Navigate;
  bool hasPickedPoint = false;
  int measurementPointCount = 0;
  double pickedPoint[3] = { 0.0, 0.0, 0.0 };
  double measurementPoints[2][3] = {
    { 0.0, 0.0, 0.0 },
    { 0.0, 0.0, 0.0 }
  };
  double measuredDistance = 0.0;
};

#endif
