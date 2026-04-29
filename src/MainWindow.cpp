#include "MainWindow.h"
#include "ui_MainWindow.h"

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QColorDialog>
#include <QComboBox>
#include <QCoreApplication>
#include <QDataStream>
#include <QDir>
#include <QDragEnterEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QMimeData>
#include <QMouseEvent>
#include <QProgressDialog>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSlider>
#include <QShowEvent>
#include <QStatusBar>
#include <QStringList>
#include <QTimer>
#include <QTextStream>
#include <QUrl>
#include <QVBoxLayout>

#include <QVTKRenderWidget.h>

#include <vtkActor.h>
#include <vtkArrowSource.h>
#include <vtkAxesActor.h>
#include <vtkBoxRepresentation.h>
#include <vtkBoxWidget2.h>
#include <vtkCallbackCommand.h>
#include <vtkCamera.h>
#include <vtkCellArray.h>
#include <vtkCellPicker.h>
#include <vtkCenterOfMass.h>
#include <vtkCleanPolyData.h>
#include <vtkCommand.h>
#include <vtkCompositeDataGeometryFilter.h>
#include <vtkDataObject.h>
#include <vtkDataSet.h>
#include <vtkErrorCode.h>
#include <vtkFeatureEdges.h>
#include <vtkGenericDataObjectReader.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkGeometryFilter.h>
#include <vtkGLTFReader.h>
#include <vtkGlyph3D.h>
#include <vtkLineSource.h>
#include <vtkMaskPoints.h>
#include <vtkMassProperties.h>
#include <vtkMath.h>
#include <vtkMatrix4x4.h>
#include <vtkNew.h>
#include <vtkOBJReader.h>
#include <vtkOrientationMarkerWidget.h>
#include <vtkOutlineFilter.h>
#include <vtkPlane.h>
#include <vtkPlanes.h>
#include <vtkPointData.h>
#include <vtkPoints.h>
#include <vtkPolyData.h>
#include <vtkPolyDataConnectivityFilter.h>
#include <vtkPolyDataMapper.h>
#include <vtkPolyDataNormals.h>
#include <vtkProperty.h>
#include <vtkRenderer.h>
#include <vtkSmoothPolyDataFilter.h>
#include <vtkSphereSource.h>
#include <vtkSTLReader.h>
#include <vtkTransform.h>
#include <vtkTransformPolyDataFilter.h>
#include <vtkTriangleFilter.h>
#include <vtkXMLPolyDataReader.h>
#include <vtksys/Encoding.hxx>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <string>

namespace
{
void debugTrace(const QString& message)
{
  const QString logPath =
      QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("modelscope3d-debug.log"));
  QFile logFile(logPath);
  if (!logFile.open(QIODevice::Append | QIODevice::Text))
  {
    return;
  }

  QTextStream stream(&logFile);
  stream << message << '\n';
}

QString formatTriple(double x, double y, double z)
{
  return QString("%1, %2, %3")
      .arg(x, 0, 'f', 3)
      .arg(y, 0, 'f', 3)
      .arg(z, 0, 'f', 3);
}

QString formatScalar(double value)
{
  return QString::number(value, 'f', 3);
}

std::string toVtkFilePath(const QString& filePath)
{
  const QString absolutePath = QDir::toNativeSeparators(QFileInfo(filePath).absoluteFilePath());
  return QFile::encodeName(absolutePath).toStdString();
}

QString vtkErrorToString(unsigned long errorCode)
{
  const char* errorText = vtkErrorCode::GetStringFromErrorCode(errorCode);
  return errorText != nullptr ? QString::fromUtf8(errorText) : QStringLiteral("未知 VTK 错误");
}

QColor defaultModelColor()
{
  return QColor::fromRgbF(0.87, 0.91, 0.96);
}

QString controlPanelInlineStyle()
{
  return QStringLiteral(
      "QFrame {"
      "background-color: #202c39;"
      "border: 1px solid #50657c;"
      "border-radius: 18px;"
      "}");
}

QString actionButtonInlineStyle()
{
  return QStringLiteral(
      "QPushButton {"
      "min-height: 56px;"
      "padding: 0 18px;"
      "margin: 3px 0;"
      "color: #f3f8fb;"
      "background-color: #2f4052;"
      "border: 2px solid #7289a2;"
      "border-radius: 16px;"
      "font-size: 14px;"
      "font-weight: 700;"
      "}"
      "QPushButton:hover {"
      "background-color: #385066;"
      "border-color: #88e5db;"
      "}"
      "QPushButton:pressed {"
      "background-color: #243342;"
      "border-color: #88e5db;"
      "}"
      "QPushButton:disabled {"
      "color: #d9e3eb;"
      "background-color: #314255;"
      "border: 2px solid #7e97b2;"
      "}");
}

QString toggleButtonInlineStyle()
{
  return QStringLiteral(
      "QPushButton {"
      "min-height: 56px;"
      "padding: 0 18px;"
      "margin: 3px 0;"
      "color: #f3f8fb;"
      "background-color: #2f4052;"
      "border: 2px solid #7289a2;"
      "border-radius: 16px;"
      "font-size: 14px;"
      "font-weight: 700;"
      "}"
      "QPushButton:hover {"
      "background-color: #385066;"
      "border-color: #88e5db;"
      "}"
      "QPushButton:pressed {"
      "background-color: #243342;"
      "border-color: #88e5db;"
      "}"
      "QPushButton:checked {"
      "color: #ffffff;"
      "background-color: #2aa4aa;"
      "border: 2px solid #c2fff7;"
      "}"
      "QPushButton:checked:hover {"
      "background-color: #34b7bd;"
      "border-color: #dbfffb;"
      "}"
      "QPushButton:checked:pressed {"
      "background-color: #238d92;"
      "border-color: #c2fff7;"
      "}"
      "QPushButton:disabled {"
      "color: #d9e3eb;"
      "background-color: #314255;"
      "border: 2px solid #7e97b2;"
      "}");
}

constexpr int DefaultOpacityPercent = 100;
constexpr int DefaultLightIntensityPercent = 100;
constexpr int DefaultHighlightPercent = 40;

QString supportedFileDialogFilter()
{
  return QStringLiteral(
      "三维模型 (*.obj *.stl *.ply *.vtk *.vtp *.gltf *.glb);;"
      "Wavefront OBJ (*.obj);;"
      "STL (*.stl);;"
      "PLY (*.ply);;"
      "传统 VTK (*.vtk);;"
      "VTK PolyData XML (*.vtp);;"
      "glTF (*.gltf *.glb)");
}

QString supportedFormatSummary()
{
  return QStringLiteral("OBJ, STL, PLY, VTK, VTP, GLTF, GLB");
}

vtkSmartPointer<vtkPolyData> clonePolyData(vtkPolyData* source)
{
  vtkSmartPointer<vtkPolyData> clone = vtkSmartPointer<vtkPolyData>::New();
  if (source != nullptr)
  {
    clone->DeepCopy(source);
  }
  return clone;
}

double boundsDiagonal(const double bounds[6])
{
  const double dx = bounds[1] - bounds[0];
  const double dy = bounds[3] - bounds[2];
  const double dz = bounds[5] - bounds[4];
  return std::sqrt(dx * dx + dy * dy + dz * dz);
}

void boundsCenter(const double bounds[6], double center[3])
{
  center[0] = 0.5 * (bounds[0] + bounds[1]);
  center[1] = 0.5 * (bounds[2] + bounds[3]);
  center[2] = 0.5 * (bounds[4] + bounds[5]);
}

vtkSmartPointer<vtkPolyData> convertDataObjectToPolyData(vtkDataObject* dataObject, QString* errorMessage)
{
  if (dataObject == nullptr)
  {
    if (errorMessage != nullptr)
    {
      *errorMessage = QStringLiteral("The reader returned no data.");
    }
    return nullptr;
  }

  if (auto* polyData = vtkPolyData::SafeDownCast(dataObject))
  {
    return clonePolyData(polyData);
  }

  if (auto* dataSet = vtkDataSet::SafeDownCast(dataObject))
  {
    vtkNew<vtkGeometryFilter> geometryFilter;
    geometryFilter->SetInputData(dataSet);
    geometryFilter->Update();
    return clonePolyData(geometryFilter->GetOutput());
  }

  vtkNew<vtkCompositeDataGeometryFilter> compositeFilter;
  compositeFilter->SetInputDataObject(dataObject);
  compositeFilter->Update();

  if (compositeFilter->GetOutput() != nullptr &&
      compositeFilter->GetOutput()->GetNumberOfPoints() > 0)
  {
    return clonePolyData(compositeFilter->GetOutput());
  }

  if (errorMessage != nullptr)
  {
    *errorMessage = QStringLiteral("The loaded dataset could not be converted to polygonal geometry.");
  }
  return nullptr;
}

enum class PlyFormat
{
  Ascii,
  BinaryLittleEndian,
  BinaryBigEndian,
  Unknown
};

enum class PlyScalarType
{
  Int8,
  UInt8,
  Int16,
  UInt16,
  Int32,
  UInt32,
  Float32,
  Float64,
  Invalid
};

struct PlyProperty
{
  QString name;
  bool isList = false;
  PlyScalarType type = PlyScalarType::Invalid;
  PlyScalarType listCountType = PlyScalarType::Invalid;
  PlyScalarType listValueType = PlyScalarType::Invalid;
};

struct PlyElement
{
  QString name;
  qint64 count = 0;
  QVector<PlyProperty> properties;
};

struct PlyHeader
{
  PlyFormat format = PlyFormat::Unknown;
  QVector<PlyElement> elements;
  qint64 dataStart = 0;
};

PlyScalarType parsePlyScalarType(const QString& rawType)
{
  const QString type = rawType.trimmed().toLower();
  if (type == QStringLiteral("char") || type == QStringLiteral("int8"))
  {
    return PlyScalarType::Int8;
  }
  if (type == QStringLiteral("uchar") || type == QStringLiteral("uint8"))
  {
    return PlyScalarType::UInt8;
  }
  if (type == QStringLiteral("short") || type == QStringLiteral("int16"))
  {
    return PlyScalarType::Int16;
  }
  if (type == QStringLiteral("ushort") || type == QStringLiteral("uint16"))
  {
    return PlyScalarType::UInt16;
  }
  if (type == QStringLiteral("int") || type == QStringLiteral("int32"))
  {
    return PlyScalarType::Int32;
  }
  if (type == QStringLiteral("uint") || type == QStringLiteral("uint32"))
  {
    return PlyScalarType::UInt32;
  }
  if (type == QStringLiteral("float") || type == QStringLiteral("float32"))
  {
    return PlyScalarType::Float32;
  }
  if (type == QStringLiteral("double") || type == QStringLiteral("float64"))
  {
    return PlyScalarType::Float64;
  }
  return PlyScalarType::Invalid;
}

bool readPlyBinaryNumber(QDataStream& stream, PlyScalarType type, double* value)
{
  switch (type)
  {
    case PlyScalarType::Int8:
    {
      qint8 data = 0;
      stream >> data;
      *value = static_cast<double>(data);
      return stream.status() == QDataStream::Ok;
    }
    case PlyScalarType::UInt8:
    {
      quint8 data = 0;
      stream >> data;
      *value = static_cast<double>(data);
      return stream.status() == QDataStream::Ok;
    }
    case PlyScalarType::Int16:
    {
      qint16 data = 0;
      stream >> data;
      *value = static_cast<double>(data);
      return stream.status() == QDataStream::Ok;
    }
    case PlyScalarType::UInt16:
    {
      quint16 data = 0;
      stream >> data;
      *value = static_cast<double>(data);
      return stream.status() == QDataStream::Ok;
    }
    case PlyScalarType::Int32:
    {
      qint32 data = 0;
      stream >> data;
      *value = static_cast<double>(data);
      return stream.status() == QDataStream::Ok;
    }
    case PlyScalarType::UInt32:
    {
      quint32 data = 0;
      stream >> data;
      *value = static_cast<double>(data);
      return stream.status() == QDataStream::Ok;
    }
    case PlyScalarType::Float32:
    {
      float data = 0.0f;
      stream >> data;
      *value = static_cast<double>(data);
      return stream.status() == QDataStream::Ok;
    }
    case PlyScalarType::Float64:
    {
      double data = 0.0;
      stream >> data;
      *value = data;
      return stream.status() == QDataStream::Ok;
    }
    default:
      return false;
  }
}

bool readPlyBinaryInteger(QDataStream& stream, PlyScalarType type, qint64* value)
{
  double numericValue = 0.0;
  if (!readPlyBinaryNumber(stream, type, &numericValue))
  {
    return false;
  }

  *value = static_cast<qint64>(numericValue);
  return true;
}

bool parsePlyHeader(QFile& file, PlyHeader* header, QString* errorMessage)
{
  PlyElement* currentElement = nullptr;
  bool sawMagic = false;

  while (!file.atEnd())
  {
    const QByteArray rawLine = file.readLine();
    const QString line = QString::fromLatin1(rawLine).trimmed();

    if (line.isEmpty())
    {
      continue;
    }

    if (!sawMagic)
    {
      if (line != QStringLiteral("ply"))
      {
        if (errorMessage != nullptr)
        {
          *errorMessage = QStringLiteral("The file is not a valid PLY file.");
        }
        return false;
      }
      sawMagic = true;
      continue;
    }

    if (line == QStringLiteral("end_header"))
    {
      header->dataStart = file.pos();
      return true;
    }

    if (line.startsWith(QStringLiteral("comment")) ||
        line.startsWith(QStringLiteral("obj_info")))
    {
      continue;
    }

    const QStringList tokens = line.split(QRegularExpression(QStringLiteral("\\s+")),
                                          Qt::SkipEmptyParts);
    if (tokens.isEmpty())
    {
      continue;
    }

    if (tokens.first() == QStringLiteral("format") && tokens.size() >= 2)
    {
      if (tokens.at(1) == QStringLiteral("ascii"))
      {
        header->format = PlyFormat::Ascii;
      }
      else if (tokens.at(1) == QStringLiteral("binary_little_endian"))
      {
        header->format = PlyFormat::BinaryLittleEndian;
      }
      else if (tokens.at(1) == QStringLiteral("binary_big_endian"))
      {
        header->format = PlyFormat::BinaryBigEndian;
      }
      else
      {
        header->format = PlyFormat::Unknown;
      }
      continue;
    }

    if (tokens.first() == QStringLiteral("element") && tokens.size() >= 3)
    {
      PlyElement element;
      element.name = tokens.at(1).toLower();
      element.count = tokens.at(2).toLongLong();
      header->elements.append(element);
      currentElement = &header->elements.last();
      continue;
    }

    if (tokens.first() == QStringLiteral("property") && currentElement != nullptr)
    {
      PlyProperty property;
      if (tokens.size() >= 5 && tokens.at(1) == QStringLiteral("list"))
      {
        property.isList = true;
        property.listCountType = parsePlyScalarType(tokens.at(2));
        property.listValueType = parsePlyScalarType(tokens.at(3));
        property.name = tokens.at(4).toLower();
      }
      else if (tokens.size() >= 3)
      {
        property.isList = false;
        property.type = parsePlyScalarType(tokens.at(1));
        property.name = tokens.at(2).toLower();
      }

      if ((property.isList &&
           (property.listCountType == PlyScalarType::Invalid ||
            property.listValueType == PlyScalarType::Invalid)) ||
          (!property.isList && property.type == PlyScalarType::Invalid))
      {
        if (errorMessage != nullptr)
        {
          *errorMessage = QStringLiteral("The PLY file uses an unsupported property type.");
        }
        return false;
      }

      currentElement->properties.append(property);
    }
  }

  if (errorMessage != nullptr)
  {
    *errorMessage = QStringLiteral("The PLY header is incomplete.");
  }
  return false;
}

bool parsePlyMesh(const QString& filePath, vtkPolyData* output, QString* errorMessage)
{
  QFile file(filePath);
  if (!file.open(QIODevice::ReadOnly))
  {
    if (errorMessage != nullptr)
    {
      *errorMessage = QStringLiteral("Unable to open the PLY file.");
    }
    return false;
  }

  PlyHeader header;
  if (!parsePlyHeader(file, &header, errorMessage))
  {
    return false;
  }

  if (header.format == PlyFormat::Unknown)
  {
    if (errorMessage != nullptr)
    {
      *errorMessage = QStringLiteral("Unsupported PLY encoding.");
    }
    return false;
  }

  const PlyElement* vertexElement = nullptr;
  const PlyElement* faceElement = nullptr;
  for (const PlyElement& element : header.elements)
  {
    if (element.name == QStringLiteral("vertex"))
    {
      vertexElement = &element;
    }
    else if (element.name == QStringLiteral("face"))
    {
      faceElement = &element;
    }
  }

  if (vertexElement == nullptr || vertexElement->count <= 0)
  {
    if (errorMessage != nullptr)
    {
      *errorMessage = QStringLiteral("The PLY file does not contain vertices.");
    }
    return false;
  }

  int xIndex = -1;
  int yIndex = -1;
  int zIndex = -1;
  for (int i = 0; i < vertexElement->properties.size(); ++i)
  {
    const QString& name = vertexElement->properties.at(i).name;
    if (name == QStringLiteral("x"))
    {
      xIndex = i;
    }
    else if (name == QStringLiteral("y"))
    {
      yIndex = i;
    }
    else if (name == QStringLiteral("z"))
    {
      zIndex = i;
    }
  }

  if (xIndex < 0 || yIndex < 0 || zIndex < 0)
  {
    if (errorMessage != nullptr)
    {
      *errorMessage = QStringLiteral("The PLY file is missing x/y/z vertex coordinates.");
    }
    return false;
  }

  vtkNew<vtkPoints> points;
  points->SetNumberOfPoints(vertexElement->count);
  vtkNew<vtkCellArray> polys;
  vtkNew<vtkCellArray> verts;

  if (header.format == PlyFormat::Ascii)
  {
    for (qint64 vertexIndex = 0; vertexIndex < vertexElement->count; )
    {
      if (file.atEnd())
      {
        if (errorMessage != nullptr)
        {
          *errorMessage = QStringLiteral("Unexpected end of file while reading PLY vertices.");
        }
        return false;
      }

      const QString line = QString::fromLatin1(file.readLine()).trimmed();
      if (line.isEmpty())
      {
        continue;
      }

      const QStringList values = line.split(QRegularExpression(QStringLiteral("\\s+")),
                                            Qt::SkipEmptyParts);
      if (values.size() < vertexElement->properties.size())
      {
        if (errorMessage != nullptr)
        {
          *errorMessage = QStringLiteral("A PLY vertex row does not match the declared property count.");
        }
        return false;
      }

      const double x = values.at(xIndex).toDouble();
      const double y = values.at(yIndex).toDouble();
      const double z = values.at(zIndex).toDouble();
      points->SetPoint(vertexIndex, x, y, z);
      verts->InsertNextCell(1);
      verts->InsertCellPoint(static_cast<vtkIdType>(vertexIndex));
      ++vertexIndex;
    }

    if (faceElement != nullptr)
    {
      int faceListPropertyIndex = -1;
      for (int i = 0; i < faceElement->properties.size(); ++i)
      {
        if (faceElement->properties.at(i).isList)
        {
          faceListPropertyIndex = i;
          break;
        }
      }

      if (faceListPropertyIndex < 0)
      {
        if (errorMessage != nullptr)
        {
          *errorMessage = QStringLiteral("The PLY face element does not contain an index list.");
        }
        return false;
      }

      for (qint64 faceIndex = 0; faceIndex < faceElement->count; )
      {
        if (file.atEnd())
        {
          if (errorMessage != nullptr)
          {
            *errorMessage = QStringLiteral("Unexpected end of file while reading PLY faces.");
          }
          return false;
        }

        const QString line = QString::fromLatin1(file.readLine()).trimmed();
        if (line.isEmpty())
        {
          continue;
        }

        const QStringList values = line.split(QRegularExpression(QStringLiteral("\\s+")),
                                              Qt::SkipEmptyParts);
        if (values.isEmpty())
        {
          continue;
        }

        const int indexCount = values.at(0).toInt();
        if (indexCount < 3 || values.size() < indexCount + 1)
        {
          ++faceIndex;
          continue;
        }

        QVector<vtkIdType> faceIds;
        faceIds.reserve(indexCount);
        for (int i = 0; i < indexCount; ++i)
        {
          faceIds.append(values.at(i + 1).toLongLong());
        }

        for (int i = 1; i + 1 < faceIds.size(); ++i)
        {
          vtkIdType triangle[3] = { faceIds.at(0), faceIds.at(i), faceIds.at(i + 1) };
          polys->InsertNextCell(3, triangle);
        }

        ++faceIndex;
      }
    }
  }
  else
  {
    QDataStream stream(&file);
    stream.setByteOrder(header.format == PlyFormat::BinaryLittleEndian
                            ? QDataStream::LittleEndian
                            : QDataStream::BigEndian);

    for (qint64 vertexIndex = 0; vertexIndex < vertexElement->count; ++vertexIndex)
    {
      double x = 0.0;
      double y = 0.0;
      double z = 0.0;

      for (int propertyIndex = 0; propertyIndex < vertexElement->properties.size(); ++propertyIndex)
      {
        const PlyProperty& property = vertexElement->properties.at(propertyIndex);
        double numericValue = 0.0;

        if (property.isList || !readPlyBinaryNumber(stream, property.type, &numericValue))
        {
          if (errorMessage != nullptr)
          {
            *errorMessage = QStringLiteral("Unable to read binary PLY vertex data.");
          }
          return false;
        }

        if (propertyIndex == xIndex)
        {
          x = numericValue;
        }
        else if (propertyIndex == yIndex)
        {
          y = numericValue;
        }
        else if (propertyIndex == zIndex)
        {
          z = numericValue;
        }
      }

      points->SetPoint(vertexIndex, x, y, z);
      verts->InsertNextCell(1);
      verts->InsertCellPoint(static_cast<vtkIdType>(vertexIndex));
    }

    if (faceElement != nullptr)
    {
      int faceListPropertyIndex = -1;
      for (int i = 0; i < faceElement->properties.size(); ++i)
      {
        if (faceElement->properties.at(i).isList)
        {
          faceListPropertyIndex = i;
          break;
        }
      }

      if (faceListPropertyIndex < 0)
      {
        if (errorMessage != nullptr)
        {
          *errorMessage = QStringLiteral("The PLY face element does not contain an index list.");
        }
        return false;
      }

      for (qint64 faceIndex = 0; faceIndex < faceElement->count; ++faceIndex)
      {
        for (int propertyIndex = 0; propertyIndex < faceElement->properties.size(); ++propertyIndex)
        {
          const PlyProperty& property = faceElement->properties.at(propertyIndex);
          if (!property.isList)
          {
            double ignoredValue = 0.0;
            if (!readPlyBinaryNumber(stream, property.type, &ignoredValue))
            {
              if (errorMessage != nullptr)
              {
                *errorMessage = QStringLiteral("Unable to read binary PLY face data.");
              }
              return false;
            }
            continue;
          }

          qint64 indexCount = 0;
          if (!readPlyBinaryInteger(stream, property.listCountType, &indexCount))
          {
            if (errorMessage != nullptr)
            {
              *errorMessage = QStringLiteral("Unable to read binary PLY face list length.");
            }
            return false;
          }

          QVector<vtkIdType> faceIds;
          faceIds.reserve(static_cast<int>(indexCount));
          for (qint64 i = 0; i < indexCount; ++i)
          {
            qint64 value = 0;
            if (!readPlyBinaryInteger(stream, property.listValueType, &value))
            {
              if (errorMessage != nullptr)
              {
                *errorMessage = QStringLiteral("Unable to read binary PLY face indices.");
              }
              return false;
            }
            faceIds.append(static_cast<vtkIdType>(value));
          }

          if (propertyIndex == faceListPropertyIndex && faceIds.size() >= 3)
          {
            for (int i = 1; i + 1 < faceIds.size(); ++i)
            {
              vtkIdType triangle[3] = { faceIds.at(0), faceIds.at(i), faceIds.at(i + 1) };
              polys->InsertNextCell(3, triangle);
            }
          }
        }
      }
    }
  }

  output->SetPoints(points);
  if (polys->GetNumberOfCells() > 0)
  {
    output->SetPolys(polys);
  }
  if (verts->GetNumberOfCells() > 0)
  {
    output->SetVerts(verts);
  }
  output->Modified();
  return output->GetNumberOfPoints() > 0;
}

vtkSmartPointer<vtkPolyData> sanitizeMesh(vtkPolyData* source)
{
  if (source == nullptr)
  {
    return nullptr;
  }

  if (source->GetNumberOfPolys() > 0 || source->GetNumberOfStrips() > 0)
  {
    vtkNew<vtkTriangleFilter> triangleFilter;
    triangleFilter->SetInputData(source);

    vtkNew<vtkCleanPolyData> cleanFilter;
    cleanFilter->SetInputConnection(triangleFilter->GetOutputPort());
    cleanFilter->Update();

    return clonePolyData(cleanFilter->GetOutput());
  }

  vtkNew<vtkCleanPolyData> cleanFilter;
  cleanFilter->SetInputData(source);
  cleanFilter->Update();
  return clonePolyData(cleanFilter->GetOutput());
}
}

MainWindow::MainWindow(QWidget* parent)
  : QMainWindow(parent)
  , ui(new Ui::MainWindow)
  , vtkWidget(nullptr)
  , emptyStateLabel(nullptr)
  , modelInfoToggleButton(nullptr)
  , colorButton(nullptr)
  , resetMaterialButton(nullptr)
  , surfaceModeButton(nullptr)
  , wireframeModeButton(nullptr)
  , opacitySlider(nullptr)
  , opacityValueLabel(nullptr)
  , lightIntensitySlider(nullptr)
  , lightIntensityValueLabel(nullptr)
  , highlightSlider(nullptr)
  , highlightValueLabel(nullptr)
  , colorPreview(nullptr)
  , surfaceAreaValueLabel(nullptr)
  , volumeValueLabel(nullptr)
  , centerValueLabel(nullptr)
  , sizeValueLabel(nullptr)
  , openEdgesValueLabel(nullptr)
  , nonManifoldValueLabel(nullptr)
  , pickedPointValueLabel(nullptr)
  , measureDistanceValueLabel(nullptr)
  , boundsButton(nullptr)
  , normalsButton(nullptr)
  , openEdgesButton(nullptr)
  , nonManifoldButton(nullptr)
  , edgeOverlayButton(nullptr)
  , orthographicButton(nullptr)
  , smoothingButton(nullptr)
  , explodeButton(nullptr)
  , explodeSlider(nullptr)
  , centerButton(nullptr)
  , normalizeButton(nullptr)
  , alignAxesButton(nullptr)
  , resetModelButton(nullptr)
  , pickButton(nullptr)
  , measureButton(nullptr)
  , clearMeasureButton(nullptr)
  , clipPlaneButton(nullptr)
  , clipAxisCombo(nullptr)
  , clipPlaneSlider(nullptr)
  , boxClipButton(nullptr)
  , currentModelColor(defaultModelColor())
  , currentOpacityPercent(DefaultOpacityPercent)
  , currentLightIntensityPercent(DefaultLightIntensityPercent)
  , currentHighlightPercent(DefaultHighlightPercent)
{
  ui->setupUi(this);
  initializeUi();
  updateEmptyState(false);
  showStatus(QStringLiteral("就绪。请打开一个模型开始浏览和分析。"));
}

MainWindow::~MainWindow()
{
  delete ui;
}

bool MainWindow::loadModelFromPath(const QString& filePath)
{
  return loadModel(filePath);
}

void MainWindow::showEvent(QShowEvent* event)
{
  QMainWindow::showEvent(event);

  if (viewerInitialized)
  {
    return;
  }

  viewerInitialized = true;
  QTimer::singleShot(0, this, [this]() {
    initializeViewer();
  });
}

void MainWindow::initializeUi()
{
  setAcceptDrops(true);
  ui->mainSplitter->setHandleWidth(0);
  ui->viewerPanel->setFrameShape(QFrame::NoFrame);
  ui->renderCard->setFrameShape(QFrame::NoFrame);
  ui->renderHost->setFrameShape(QFrame::NoFrame);
  ui->infoPanel->setFrameShape(QFrame::NoFrame);
  ui->inspectorCard->setFrameShape(QFrame::NoFrame);
  ui->fileInfoCard->setFrameShape(QFrame::NoFrame);
  ui->tipCard->setFrameShape(QFrame::NoFrame);
  setWindowTitle(QStringLiteral("ModelScope3D 模型浏览器"));

  ui->inspectorTitle->setText(QStringLiteral("模型信息"));
  ui->fileNameLabel->setText(QStringLiteral("文件"));
  ui->formatTextLabel->setText(QStringLiteral("格式"));
  ui->pointsLabel->setText(QStringLiteral("点数"));
  ui->polysLabel->setText(QStringLiteral("面数"));
  ui->boundsMinLabel->setText(QStringLiteral("最小边界"));
  ui->boundsMaxLabel->setText(QStringLiteral("最大边界"));
  ui->tipTitle->setText(QStringLiteral("操作说明"));
  ui->tipBody->setText(
      QStringLiteral("按住鼠标左键旋转视角，按住中键平移，滚轮缩放。"
                     "可在右侧分析面板中进行拾取、测距、裁剪和框选隔离。"));

  ui->inspectorTitle->hide();
  modelInfoToggleButton = new QPushButton(ui->inspectorCard);
  modelInfoToggleButton->setObjectName(QStringLiteral("sectionToggleButton"));
  modelInfoToggleButton->setCheckable(true);
  modelInfoToggleButton->setChecked(modelInfoExpanded);
  modelInfoToggleButton->setCursor(Qt::PointingHandCursor);
  modelInfoToggleButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  ui->inspectorLayout->insertWidget(0, modelInfoToggleButton);

  auto updateModelInfoToggle = [this]() {
    if (modelInfoToggleButton == nullptr)
    {
      return;
    }

    modelInfoToggleButton->setText(
        modelInfoExpanded ? QStringLiteral("模型信息  ▾") : QStringLiteral("模型信息  ▸"));
  };

  connect(modelInfoToggleButton, &QPushButton::toggled, this, [this, updateModelInfoToggle](bool expanded) {
    modelInfoExpanded = expanded;
    ui->fileInfoCard->setVisible(expanded);
    updateModelInfoToggle();
  });
  updateModelInfoToggle();

  auto* inspectorScrollArea = new QScrollArea(ui->infoPanel);
  inspectorScrollArea->setObjectName(QStringLiteral("inspectorScrollArea"));
  inspectorScrollArea->setWidgetResizable(true);
  inspectorScrollArea->setFrameShape(QFrame::NoFrame);
  inspectorScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  inspectorScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  inspectorScrollArea->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
  inspectorScrollArea->viewport()->setStyleSheet(QStringLiteral("background: transparent; border: none;"));

  auto* inspectorContainer = new QWidget(inspectorScrollArea);
  inspectorContainer->setObjectName(QStringLiteral("inspectorContainer"));
  auto* inspectorContainerLayout = new QVBoxLayout(inspectorContainer);
  inspectorContainerLayout->setContentsMargins(0, 0, 0, 0);
  inspectorContainerLayout->setSpacing(0);

  ui->infoLayout->removeWidget(ui->inspectorCard);
  inspectorContainerLayout->addWidget(ui->inspectorCard);
  inspectorScrollArea->setWidget(inspectorContainer);
  ui->infoLayout->insertWidget(0, inspectorScrollArea, 1);
  ui->infoLayout->setStretch(0, 1);

  initializeMaterialControls();
  initializeInspectorExtensions();
  initializeVisualizationControls();
  initializeAnalysisControls();

  auto* fileMenu = menuBar()->addMenu(QStringLiteral("文件"));
  auto* openAction = fileMenu->addAction(QStringLiteral("打开模型..."));
  openAction->setShortcut(QKeySequence::Open);
  connect(openAction, &QAction::triggered, this, &MainWindow::openModel);

  auto* viewMenu = menuBar()->addMenu(QStringLiteral("视图"));
  auto* resetViewAction = viewMenu->addAction(QStringLiteral("重置相机"));
  connect(resetViewAction, &QAction::triggered, this, &MainWindow::resetCamera);

  viewMenu->addSeparator();

#if 0

  auto* displayMenu = viewMenu->addMenu(QStringLiteral("显示模式"));
  auto* displayModeGroup = new QActionGroup(this);
  displayModeGroup->setExclusive(true);

  auto* surfaceAction = displayMenu->addAction(QStringLiteral("表面"));
  surfaceAction->setCheckable(true);
  surfaceAction->setChecked(true);
  displayModeGroup->addAction(surfaceAction);
  connect(surfaceAction, &QAction::triggered, this, &MainWindow::setSurfaceMode);

  auto* wireframeAction = displayMenu->addAction(QStringLiteral("线框"));
  wireframeAction->setCheckable(true);
  displayModeGroup->addAction(wireframeAction);
  connect(wireframeAction, &QAction::triggered, this, &MainWindow::setWireframeMode);

  auto* backgroundMenu = viewMenu->addMenu(QStringLiteral("背景"));
  #endif
  auto* backgroundMenu = viewMenu->addMenu(QStringLiteral("鑳屾櫙"));
  auto* backgroundGroup = new QActionGroup(this);
  backgroundGroup->setExclusive(true);

  const QStringList backgroundNames = {
    QStringLiteral("深蓝"),
    QStringLiteral("暖色工作室"),
    QStringLiteral("中性实验室")
  };

  for (int i = 0; i < backgroundNames.size(); ++i)
  {
    auto* action = backgroundMenu->addAction(backgroundNames.at(i));
    action->setCheckable(true);
    action->setChecked(i == 0);
    backgroundGroup->addAction(action);
    connect(action, &QAction::triggered, this, [this, i, backgroundNames]() {
      changeBackgroundPreset(i);
      showStatus(QStringLiteral("背景预设：%1").arg(backgroundNames.at(i)));
    });
  }

  auto* viewportLayout = new QGridLayout(ui->renderHost);
  viewportLayout->setContentsMargins(0, 0, 0, 0);
  viewportLayout->setSpacing(0);

  vtkWidget = new QVTKRenderWidget(ui->renderHost);
  vtkWidget->setObjectName(QStringLiteral("vtkViewport"));
  vtkWidget->installEventFilter(this);
  viewportLayout->addWidget(vtkWidget, 0, 0);

  emptyStateLabel = new QLabel(ui->renderHost);
  emptyStateLabel->setObjectName(QStringLiteral("emptyStateBadge"));
  emptyStateLabel->setAlignment(Qt::AlignCenter);
  emptyStateLabel->setText(
      QStringLiteral("将 OBJ、STL、PLY、VTK、VTP、GLTF 或 GLB 文件拖到这里\n"
                     "或使用“文件 -> 打开模型...”"));
  emptyStateLabel->setAttribute(Qt::WA_TransparentForMouseEvents, true);
  viewportLayout->addWidget(emptyStateLabel, 0, 0, Qt::AlignCenter);

  ui->infoPanel->setMinimumWidth(340);
  ui->infoPanel->setMaximumWidth(460);
  ui->mainSplitter->setStretchFactor(0, 1);
  ui->mainSplitter->setStretchFactor(1, 0);
  ui->mainSplitter->setSizes(QList<int>({ 1040, 380 }));
  statusBar()->setSizeGripEnabled(false);
}

void MainWindow::initializeViewer()
{
  renderWindow = vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New();
  renderWindow->SetMultiSamples(0);

  renderer = vtkSmartPointer<vtkRenderer>::New();
  renderer->UseFXAAOff();

  mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
  mapper->ScalarVisibilityOff();

  actor = vtkSmartPointer<vtkActor>::New();
  actor->SetMapper(mapper);
  actor->SetPickable(1);

  boundsMapper = vtkSmartPointer<vtkPolyDataMapper>::New();
  boundsActor = vtkSmartPointer<vtkActor>::New();
  boundsActor->SetMapper(boundsMapper);
  boundsActor->GetProperty()->SetColor(0.95, 0.82, 0.28);
  boundsActor->GetProperty()->SetLineWidth(1.8f);
  boundsActor->SetPickable(0);
  boundsActor->SetVisibility(0);

  openEdgesMapper = vtkSmartPointer<vtkPolyDataMapper>::New();
  openEdgesActor = vtkSmartPointer<vtkActor>::New();
  openEdgesActor->SetMapper(openEdgesMapper);
  openEdgesActor->GetProperty()->SetColor(0.25, 0.88, 0.67);
  openEdgesActor->GetProperty()->SetLineWidth(3.0f);
  openEdgesActor->SetPickable(0);
  openEdgesActor->SetVisibility(0);

  nonManifoldMapper = vtkSmartPointer<vtkPolyDataMapper>::New();
  nonManifoldActor = vtkSmartPointer<vtkActor>::New();
  nonManifoldActor->SetMapper(nonManifoldMapper);
  nonManifoldActor->GetProperty()->SetColor(0.95, 0.36, 0.32);
  nonManifoldActor->GetProperty()->SetLineWidth(4.0f);
  nonManifoldActor->SetPickable(0);
  nonManifoldActor->SetVisibility(0);

  normalsMapper = vtkSmartPointer<vtkPolyDataMapper>::New();
  normalsActor = vtkSmartPointer<vtkActor>::New();
  normalsActor->SetMapper(normalsMapper);
  normalsActor->GetProperty()->SetColor(0.46, 0.74, 1.0);
  normalsActor->SetPickable(0);
  normalsActor->SetVisibility(0);

  pickedPointMapper = vtkSmartPointer<vtkPolyDataMapper>::New();
  pickedPointActor = vtkSmartPointer<vtkActor>::New();
  pickedPointActor->SetMapper(pickedPointMapper);
  pickedPointActor->GetProperty()->SetColor(1.0, 0.82, 0.18);
  pickedPointActor->SetPickable(0);
  pickedPointActor->SetVisibility(0);

  measureLineMapper = vtkSmartPointer<vtkPolyDataMapper>::New();
  measureLineActor = vtkSmartPointer<vtkActor>::New();
  measureLineActor->SetMapper(measureLineMapper);
  measureLineActor->GetProperty()->SetColor(1.0, 0.55, 0.24);
  measureLineActor->GetProperty()->SetLineWidth(3.2f);
  measureLineActor->SetPickable(0);
  measureLineActor->SetVisibility(0);

  measurePointMapperA = vtkSmartPointer<vtkPolyDataMapper>::New();
  measurePointActorA = vtkSmartPointer<vtkActor>::New();
  measurePointActorA->SetMapper(measurePointMapperA);
  measurePointActorA->GetProperty()->SetColor(0.95, 0.55, 0.22);
  measurePointActorA->SetPickable(0);
  measurePointActorA->SetVisibility(0);

  measurePointMapperB = vtkSmartPointer<vtkPolyDataMapper>::New();
  measurePointActorB = vtkSmartPointer<vtkActor>::New();
  measurePointActorB->SetMapper(measurePointMapperB);
  measurePointActorB->GetProperty()->SetColor(0.95, 0.55, 0.22);
  measurePointActorB->SetPickable(0);
  measurePointActorB->SetVisibility(0);

  clipPlane = vtkSmartPointer<vtkPlane>::New();
  boxRepresentation = vtkSmartPointer<vtkBoxRepresentation>::New();
  boxRepresentation->SetPlaceFactor(1.0);
  boxRepresentation->InsideOutOn();

  boxWidget = vtkSmartPointer<vtkBoxWidget2>::New();
  boxWidget->SetRepresentation(boxRepresentation);

  boxWidgetCallback = vtkSmartPointer<vtkCallbackCommand>::New();
  boxWidgetCallback->SetClientData(this);
  boxWidgetCallback->SetCallback(&MainWindow::onBoxWidgetInteraction);

  renderer->AddActor(actor);
  renderer->AddActor(boundsActor);
  renderer->AddActor(openEdgesActor);
  renderer->AddActor(nonManifoldActor);
  renderer->AddActor(normalsActor);
  renderer->AddActor(pickedPointActor);
  renderer->AddActor(measureLineActor);
  renderer->AddActor(measurePointActorA);
  renderer->AddActor(measurePointActorB);
  setBackgroundGradient(0.06, 0.08, 0.11, 0.16, 0.21, 0.28);

  vtkWidget->setRenderWindow(renderWindow);
  vtkWidget->renderWindow()->AddRenderer(renderer);

  if (vtkWidget->interactor() != nullptr)
  {
    boxWidget->SetInteractor(vtkWidget->interactor());
    boxWidget->SetCurrentRenderer(renderer);
    boxWidget->AddObserver(vtkCommand::InteractionEvent, boxWidgetCallback);
    boxWidget->AddObserver(vtkCommand::EndInteractionEvent, boxWidgetCallback);
    boxWidget->SetEnabled(0);
  }
}

void MainWindow::initializeMaterialControls()
{
  auto* materialCard = new QFrame(ui->infoPanel);
  materialCard->setObjectName(QStringLiteral("materialCard"));

  auto* materialLayout = new QVBoxLayout(materialCard);
  materialLayout->setContentsMargins(16, 16, 16, 16);
  materialLayout->setSpacing(14);

  auto* materialTitle = new QLabel(QStringLiteral("材质"), materialCard);
  materialTitle->setObjectName(QStringLiteral("materialTitle"));
  materialLayout->addWidget(materialTitle);
#if 0

  auto* displayModeLabel = new QLabel(QStringLiteral("鏄剧ず妯″紡"), materialCard);
  displayModeLabel->setObjectName(QStringLiteral("materialLabel"));
  materialLayout->addWidget(displayModeLabel);

  auto* displayModePanel = new QFrame(materialCard);
  displayModePanel->setObjectName(QStringLiteral("buttonGroupPanel"));
  displayModePanel->setStyleSheet(controlPanelInlineStyle());
  auto* displayModeLayout = new QGridLayout(displayModePanel);
  displayModeLayout->setContentsMargins(12, 12, 12, 12);
  displayModeLayout->setHorizontalSpacing(8);
  displayModeLayout->setVerticalSpacing(8);

  surfaceModeButton = new QPushButton(QStringLiteral("琛ㄩ潰"), displayModePanel);
  surfaceModeButton->setObjectName(QStringLiteral("controlToggleButton"));
  surfaceModeButton->setStyleSheet(toggleButtonInlineStyle());
  surfaceModeButton->setCheckable(true);
  surfaceModeButton->setChecked(true);
  surfaceModeButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

  wireframeModeButton = new QPushButton(QStringLiteral("绾挎"), displayModePanel);
  wireframeModeButton->setObjectName(QStringLiteral("controlToggleButton"));
  wireframeModeButton->setStyleSheet(toggleButtonInlineStyle());
  wireframeModeButton->setCheckable(true);
  wireframeModeButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

  displayModeLayout->addWidget(surfaceModeButton, 0, 0);
  displayModeLayout->addWidget(wireframeModeButton, 0, 1);
  displayModeLayout->setColumnStretch(0, 1);
  displayModeLayout->setColumnStretch(1, 1);
  materialLayout->addWidget(displayModePanel);

  registerModelControl(surfaceModeButton);
  registerModelControl(wireframeModeButton);

  #endif

  auto* displayModeLabel =
      new QLabel(QString::fromUtf16(u"\u663E\u793A\u6A21\u5F0F"), materialCard);
  displayModeLabel->setObjectName(QStringLiteral("materialLabel"));
  materialLayout->addWidget(displayModeLabel);

  auto* displayModePanel = new QFrame(materialCard);
  displayModePanel->setObjectName(QStringLiteral("buttonGroupPanel"));
  displayModePanel->setStyleSheet(controlPanelInlineStyle());
  auto* displayModeLayout = new QGridLayout(displayModePanel);
  displayModeLayout->setContentsMargins(12, 12, 12, 12);
  displayModeLayout->setHorizontalSpacing(8);
  displayModeLayout->setVerticalSpacing(8);

  surfaceModeButton =
      new QPushButton(QString::fromUtf16(u"\u8868\u9762"), displayModePanel);
  surfaceModeButton->setObjectName(QStringLiteral("controlToggleButton"));
  surfaceModeButton->setStyleSheet(toggleButtonInlineStyle());
  surfaceModeButton->setCheckable(true);
  surfaceModeButton->setChecked(true);
  surfaceModeButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

  wireframeModeButton =
      new QPushButton(QString::fromUtf16(u"\u7EBF\u6846"), displayModePanel);
  wireframeModeButton->setObjectName(QStringLiteral("controlToggleButton"));
  wireframeModeButton->setStyleSheet(toggleButtonInlineStyle());
  wireframeModeButton->setCheckable(true);
  wireframeModeButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

  displayModeLayout->addWidget(surfaceModeButton, 0, 0);
  displayModeLayout->addWidget(wireframeModeButton, 0, 1);
  displayModeLayout->setColumnStretch(0, 1);
  displayModeLayout->setColumnStretch(1, 1);
  materialLayout->addWidget(displayModePanel);

  registerModelControl(surfaceModeButton);
  registerModelControl(wireframeModeButton);

  auto* colorRow = new QHBoxLayout();
  colorRow->setSpacing(10);

  auto* colorLabel = new QLabel(QStringLiteral("颜色"), materialCard);
  colorLabel->setObjectName(QStringLiteral("materialLabel"));
  colorRow->addWidget(colorLabel);
  colorRow->addStretch();

  colorPreview = new QFrame(materialCard);
  colorPreview->setObjectName(QStringLiteral("colorPreview"));
  colorPreview->setFixedSize(24, 24);
  colorRow->addWidget(colorPreview);

  colorButton = new QPushButton(QStringLiteral("选择颜色"), materialCard);
  colorButton->setMinimumWidth(118);
  colorButton->setObjectName(QStringLiteral("controlActionButton"));
  colorButton->setStyleSheet(actionButtonInlineStyle());
  colorRow->addWidget(colorButton);
  registerModelControl(colorButton);

  materialLayout->addLayout(colorRow);

  auto* presetBlock = new QVBoxLayout();
  presetBlock->setSpacing(10);

  auto* presetLabel = new QLabel(QStringLiteral("预设"), materialCard);
  presetLabel->setObjectName(QStringLiteral("materialLabel"));
  presetBlock->addWidget(presetLabel);

  auto* presetGrid = new QGridLayout();
  presetGrid->setHorizontalSpacing(8);
  presetGrid->setVerticalSpacing(8);

  const struct
  {
    QString name;
    QColor color;
  } presets[] = {
    { QStringLiteral("银白"), QColor("#dce8f1") },
    { QStringLiteral("珊瑚"), QColor("#e98d73") },
    { QStringLiteral("薄荷"), QColor("#53c7b4") },
    { QStringLiteral("古铜"), QColor("#d7a44b") },
    { QStringLiteral("蓝色"), QColor("#5e88d4") }
  };

  for (int i = 0; i < static_cast<int>(std::size(presets)); ++i)
  {
    const auto& preset = presets[i];
    auto* presetButton = new QPushButton(preset.name, materialCard);
    presetButton->setObjectName(QStringLiteral("presetColorButton"));
    presetButton->setMinimumSize(86, 34);
    presetButton->setProperty("presetColor", preset.color.name(QColor::HexRgb));
    presetButton->setStyleSheet(
        QString("QPushButton#presetColorButton {"
                "background-color: %1;"
                "color: %2;"
                "border: 1px solid rgba(255,255,255,0.18);"
                "border-radius: 12px;"
                "padding: 0 10px; }"
                "QPushButton#presetColorButton:hover {"
                "border-color: #eef4f8; }")
            .arg(preset.color.name(QColor::HexRgb),
                 preset.color.lightness() < 140 ? QStringLiteral("#f7fbfd")
                                                : QStringLiteral("#0c1117")));

    connect(presetButton, &QPushButton::clicked, this, [this, preset]() {
      applyPresetColor(preset.color, preset.name);
    });

    colorPresetButtons.append(presetButton);
    registerModelControl(presetButton);
    presetGrid->addWidget(presetButton, i / 3, i % 3);
  }

  presetBlock->addLayout(presetGrid);
  materialLayout->addLayout(presetBlock);

  auto* opacityBlock = new QVBoxLayout();
  opacityBlock->setSpacing(6);

  auto* opacityLabel = new QLabel(QStringLiteral("不透明度"), materialCard);
  opacityLabel->setObjectName(QStringLiteral("materialLabel"));
  opacityBlock->addWidget(opacityLabel);

  auto* opacityRow = new QHBoxLayout();
  opacityRow->setSpacing(10);

  opacitySlider = new QSlider(Qt::Horizontal, materialCard);
  opacitySlider->setObjectName(QStringLiteral("opacitySlider"));
  opacitySlider->setRange(0, 100);
  opacitySlider->setSingleStep(1);
  opacitySlider->setPageStep(10);
  opacitySlider->setValue(currentOpacityPercent);
  opacityRow->addWidget(opacitySlider, 1);
  registerModelControl(opacitySlider);

  opacityValueLabel = new QLabel(materialCard);
  opacityValueLabel->setObjectName(QStringLiteral("opacityValueLabel"));
  opacityValueLabel->setMinimumWidth(52);
  opacityValueLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
  opacityRow->addWidget(opacityValueLabel);

  opacityBlock->addLayout(opacityRow);
  materialLayout->addLayout(opacityBlock);

  auto* lightBlock = new QVBoxLayout();
  lightBlock->setSpacing(6);

  auto* lightLabel = new QLabel(QStringLiteral("光照"), materialCard);
  lightLabel->setObjectName(QStringLiteral("materialLabel"));
  lightBlock->addWidget(lightLabel);

  auto* lightRow = new QHBoxLayout();
  lightRow->setSpacing(10);

  lightIntensitySlider = new QSlider(Qt::Horizontal, materialCard);
  lightIntensitySlider->setObjectName(QStringLiteral("materialSlider"));
  lightIntensitySlider->setRange(0, 180);
  lightIntensitySlider->setSingleStep(5);
  lightIntensitySlider->setPageStep(10);
  lightIntensitySlider->setValue(currentLightIntensityPercent);
  lightRow->addWidget(lightIntensitySlider, 1);
  registerModelControl(lightIntensitySlider);

  lightIntensityValueLabel = new QLabel(materialCard);
  lightIntensityValueLabel->setObjectName(QStringLiteral("opacityValueLabel"));
  lightIntensityValueLabel->setMinimumWidth(52);
  lightIntensityValueLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
  lightRow->addWidget(lightIntensityValueLabel);

  lightBlock->addLayout(lightRow);
  materialLayout->addLayout(lightBlock);

  auto* highlightBlock = new QVBoxLayout();
  highlightBlock->setSpacing(6);

  auto* highlightLabel = new QLabel(QStringLiteral("高光"), materialCard);
  highlightLabel->setObjectName(QStringLiteral("materialLabel"));
  highlightBlock->addWidget(highlightLabel);

  auto* highlightRow = new QHBoxLayout();
  highlightRow->setSpacing(10);

  highlightSlider = new QSlider(Qt::Horizontal, materialCard);
  highlightSlider->setObjectName(QStringLiteral("materialSlider"));
  highlightSlider->setRange(0, 100);
  highlightSlider->setSingleStep(1);
  highlightSlider->setPageStep(10);
  highlightSlider->setValue(currentHighlightPercent);
  highlightRow->addWidget(highlightSlider, 1);
  registerModelControl(highlightSlider);

  highlightValueLabel = new QLabel(materialCard);
  highlightValueLabel->setObjectName(QStringLiteral("opacityValueLabel"));
  highlightValueLabel->setMinimumWidth(52);
  highlightValueLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
  highlightRow->addWidget(highlightValueLabel);

  highlightBlock->addLayout(highlightRow);
  materialLayout->addLayout(highlightBlock);

  resetMaterialButton = new QPushButton(QStringLiteral("重置材质"), materialCard);
  resetMaterialButton->setObjectName(QStringLiteral("controlActionButton"));
  resetMaterialButton->setStyleSheet(actionButtonInlineStyle());
  materialLayout->addWidget(resetMaterialButton);
  registerModelControl(resetMaterialButton);

  ui->inspectorLayout->insertWidget(2, materialCard);

  connect(surfaceModeButton, &QPushButton::clicked, this, &MainWindow::setSurfaceMode);
  connect(wireframeModeButton, &QPushButton::clicked, this, &MainWindow::setWireframeMode);
  connect(colorButton, &QPushButton::clicked, this, &MainWindow::chooseModelColor);
  connect(opacitySlider, &QSlider::valueChanged, this, &MainWindow::changeModelOpacity);
  connect(lightIntensitySlider, &QSlider::valueChanged, this, &MainWindow::changeLightIntensity);
  connect(highlightSlider, &QSlider::valueChanged, this, &MainWindow::changeHighlight);
  connect(resetMaterialButton, &QPushButton::clicked, this, &MainWindow::resetMaterialAppearance);

  updateMaterialUi();
}

void MainWindow::initializeInspectorExtensions()
{
  auto addMetricRow = [this](const QString& labelText, QLabel** valueLabel) {
    auto* value = new QLabel(ui->fileInfoCard);
    value->setObjectName(QStringLiteral("boundsMaxValue"));
    value->setWordWrap(true);
    ui->fileInfoLayout->addRow(labelText, value);
    *valueLabel = value;
  };

  addMetricRow(QStringLiteral("表面积"), &surfaceAreaValueLabel);
  addMetricRow(QStringLiteral("体积"), &volumeValueLabel);
  addMetricRow(QStringLiteral("中心"), &centerValueLabel);
  addMetricRow(QStringLiteral("尺寸"), &sizeValueLabel);
  addMetricRow(QStringLiteral("开边数量"), &openEdgesValueLabel);
  addMetricRow(QStringLiteral("非流形"), &nonManifoldValueLabel);
}

void MainWindow::initializeVisualizationControls()
{
  auto* card = new QFrame(ui->infoPanel);
  card->setObjectName(QStringLiteral("materialCard"));

  auto* layout = new QVBoxLayout(card);
  layout->setContentsMargins(16, 16, 16, 16);
  layout->setSpacing(12);

  auto* title = new QLabel(QStringLiteral("可视化"), card);
  title->setObjectName(QStringLiteral("materialTitle"));
  layout->addWidget(title);

  auto* togglePanel = new QFrame(card);
  togglePanel->setObjectName(QStringLiteral("buttonGroupPanel"));
  togglePanel->setStyleSheet(controlPanelInlineStyle());
  auto* togglePanelLayout = new QVBoxLayout(togglePanel);
  togglePanelLayout->setContentsMargins(12, 12, 12, 12);
  togglePanelLayout->setSpacing(0);
  layout->addWidget(togglePanel);

  auto* toggles = new QGridLayout();
  toggles->setHorizontalSpacing(8);
  toggles->setVerticalSpacing(8);

  auto createToggle = [this, togglePanel](const QString& text) {
    auto* button = new QPushButton(text, togglePanel);
    button->setObjectName(QStringLiteral("controlToggleButton"));
    button->setStyleSheet(toggleButtonInlineStyle());
    button->setCheckable(true);
    button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    registerModelControl(button);
    return button;
  };

  boundsButton = createToggle(QStringLiteral("边框"));
  normalsButton = createToggle(QStringLiteral("法线"));
  openEdgesButton = createToggle(QStringLiteral("开边"));
  nonManifoldButton = createToggle(QStringLiteral("非流形"));
  edgeOverlayButton = createToggle(QStringLiteral("显示网格"));
  orthographicButton = createToggle(QStringLiteral("正交"));
  smoothingButton = createToggle(QStringLiteral("平滑"));
  explodeButton = createToggle(QStringLiteral("炸开"));

  toggles->addWidget(boundsButton, 0, 0);
  toggles->addWidget(normalsButton, 0, 1);
  toggles->addWidget(openEdgesButton, 1, 0);
  toggles->addWidget(nonManifoldButton, 1, 1);
  toggles->addWidget(edgeOverlayButton, 2, 0);
  toggles->addWidget(orthographicButton, 2, 1);
  toggles->addWidget(smoothingButton, 3, 0);
  toggles->addWidget(explodeButton, 3, 1);
  toggles->setColumnStretch(0, 1);
  toggles->setColumnStretch(1, 1);
  togglePanelLayout->addLayout(toggles);

  auto* explodeLabel = new QLabel(QStringLiteral("炸开强度"), card);
  explodeLabel->setObjectName(QStringLiteral("materialLabel"));
  layout->addWidget(explodeLabel);

  explodeSlider = new QSlider(Qt::Horizontal, card);
  explodeSlider->setObjectName(QStringLiteral("materialSlider"));
  explodeSlider->setRange(0, 100);
  explodeSlider->setValue(explodeAmountPercent);
  layout->addWidget(explodeSlider);
  registerModelControl(explodeSlider);

  auto* transformsTitle = new QLabel(QStringLiteral("几何工具"), card);
  transformsTitle->setObjectName(QStringLiteral("materialLabel"));
  layout->addWidget(transformsTitle);

  auto* transformPanel = new QFrame(card);
  transformPanel->setObjectName(QStringLiteral("buttonGroupPanel"));
  transformPanel->setStyleSheet(controlPanelInlineStyle());
  auto* transformPanelLayout = new QVBoxLayout(transformPanel);
  transformPanelLayout->setContentsMargins(12, 12, 12, 12);
  transformPanelLayout->setSpacing(0);
  layout->addWidget(transformPanel);

  auto* transformGrid = new QGridLayout();
  transformGrid->setHorizontalSpacing(8);
  transformGrid->setVerticalSpacing(8);

  centerButton = new QPushButton(QStringLiteral("居中"), card);
  normalizeButton = new QPushButton(QStringLiteral("归一化"), card);
  alignAxesButton = new QPushButton(QStringLiteral("对齐坐标轴"), card);
  resetModelButton = new QPushButton(QStringLiteral("重置几何"), card);

  transformGrid->addWidget(centerButton, 0, 0);
  transformGrid->addWidget(normalizeButton, 0, 1);
  transformGrid->addWidget(alignAxesButton, 1, 0);
  transformGrid->addWidget(resetModelButton, 1, 1);
  transformPanelLayout->addLayout(transformGrid);

  registerModelControl(centerButton);
  registerModelControl(normalizeButton);
  registerModelControl(alignAxesButton);
  registerModelControl(resetModelButton);
  centerButton->setObjectName(QStringLiteral("controlActionButton"));
  normalizeButton->setObjectName(QStringLiteral("controlActionButton"));
  alignAxesButton->setObjectName(QStringLiteral("controlActionButton"));
  resetModelButton->setObjectName(QStringLiteral("controlActionButton"));
  centerButton->setStyleSheet(actionButtonInlineStyle());
  normalizeButton->setStyleSheet(actionButtonInlineStyle());
  alignAxesButton->setStyleSheet(actionButtonInlineStyle());
  resetModelButton->setStyleSheet(actionButtonInlineStyle());
  centerButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  normalizeButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  alignAxesButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  resetModelButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  transformGrid->setColumnStretch(0, 1);
  transformGrid->setColumnStretch(1, 1);

  ui->inspectorLayout->insertWidget(3, card);

  connect(boundsButton, &QPushButton::toggled, this, &MainWindow::toggleBounds);
  connect(normalsButton, &QPushButton::toggled, this, &MainWindow::toggleNormals);
  connect(openEdgesButton, &QPushButton::toggled, this, &MainWindow::toggleOpenEdges);
  connect(nonManifoldButton, &QPushButton::toggled, this, &MainWindow::toggleNonManifold);
  connect(edgeOverlayButton, &QPushButton::toggled, this, &MainWindow::toggleEdgeOverlay);
  connect(orthographicButton, &QPushButton::toggled, this, &MainWindow::toggleOrthographic);
  connect(smoothingButton, &QPushButton::toggled, this, &MainWindow::toggleSmoothing);
  connect(explodeButton, &QPushButton::toggled, this, &MainWindow::toggleExplode);
  connect(explodeSlider, &QSlider::valueChanged, this, &MainWindow::changeExplodeAmount);
  connect(centerButton, &QPushButton::clicked, this, &MainWindow::centerModel);
  connect(normalizeButton, &QPushButton::clicked, this, &MainWindow::normalizeModel);
  connect(alignAxesButton, &QPushButton::clicked, this, &MainWindow::alignModelToAxes);
  connect(resetModelButton, &QPushButton::clicked, this, &MainWindow::resetModelEdits);
}

void MainWindow::initializeAnalysisControls()
{
  auto* card = new QFrame(ui->infoPanel);
  card->setObjectName(QStringLiteral("materialCard"));

  auto* layout = new QVBoxLayout(card);
  layout->setContentsMargins(16, 16, 16, 16);
  layout->setSpacing(12);

  auto* title = new QLabel(QStringLiteral("分析"), card);
  title->setObjectName(QStringLiteral("materialTitle"));
  layout->addWidget(title);

  auto* toolPanel = new QFrame(card);
  toolPanel->setObjectName(QStringLiteral("buttonGroupPanel"));
  toolPanel->setStyleSheet(controlPanelInlineStyle());
  auto* toolPanelLayout = new QVBoxLayout(toolPanel);
  toolPanelLayout->setContentsMargins(12, 12, 12, 12);
  toolPanelLayout->setSpacing(0);
  layout->addWidget(toolPanel);

  auto* toolGrid = new QGridLayout();
  toolGrid->setHorizontalSpacing(8);
  toolGrid->setVerticalSpacing(8);

  pickButton = new QPushButton(QStringLiteral("拾取点"), card);
  pickButton->setCheckable(true);
  measureButton = new QPushButton(QStringLiteral("测距"), card);
  measureButton->setCheckable(true);
  clearMeasureButton = new QPushButton(QStringLiteral("清除测量"), card);
  boxClipButton = new QPushButton(QStringLiteral("框选裁剪"), card);
  boxClipButton->setCheckable(true);

  toolGrid->addWidget(pickButton, 0, 0);
  toolGrid->addWidget(measureButton, 0, 1);
  toolGrid->addWidget(clearMeasureButton, 1, 0);
  toolGrid->addWidget(boxClipButton, 1, 1);
  toolPanelLayout->addLayout(toolGrid);

  registerModelControl(pickButton);
  registerModelControl(measureButton);
  registerModelControl(clearMeasureButton);
  registerModelControl(boxClipButton);
  pickButton->setObjectName(QStringLiteral("controlToggleButton"));
  measureButton->setObjectName(QStringLiteral("controlToggleButton"));
  clearMeasureButton->setObjectName(QStringLiteral("controlActionButton"));
  boxClipButton->setObjectName(QStringLiteral("controlToggleButton"));
  pickButton->setStyleSheet(toggleButtonInlineStyle());
  measureButton->setStyleSheet(toggleButtonInlineStyle());
  clearMeasureButton->setStyleSheet(actionButtonInlineStyle());
  boxClipButton->setStyleSheet(toggleButtonInlineStyle());
  pickButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  measureButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  clearMeasureButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  boxClipButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  toolGrid->setColumnStretch(0, 1);
  toolGrid->setColumnStretch(1, 1);

  auto* pickedLabel = new QLabel(QStringLiteral("拾取点"), card);
  pickedLabel->setObjectName(QStringLiteral("materialLabel"));
  layout->addWidget(pickedLabel);

  pickedPointValueLabel = new QLabel(card);
  pickedPointValueLabel->setObjectName(QStringLiteral("boundsMaxValue"));
  pickedPointValueLabel->setWordWrap(true);
  layout->addWidget(pickedPointValueLabel);

  auto* distanceLabel = new QLabel(QStringLiteral("距离"), card);
  distanceLabel->setObjectName(QStringLiteral("materialLabel"));
  layout->addWidget(distanceLabel);

  measureDistanceValueLabel = new QLabel(card);
  measureDistanceValueLabel->setObjectName(QStringLiteral("boundsMaxValue"));
  layout->addWidget(measureDistanceValueLabel);

  clipPlaneButton = new QPushButton(QStringLiteral("裁剪平面"), card);
  clipPlaneButton->setCheckable(true);
  registerModelControl(clipPlaneButton);
  clipPlaneButton->setObjectName(QStringLiteral("controlToggleButton"));
  clipPlaneButton->setStyleSheet(toggleButtonInlineStyle());
  clipPlaneButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  layout->addWidget(clipPlaneButton);

  auto* clipAxisRow = new QHBoxLayout();
  clipAxisRow->setSpacing(8);

  auto* clipAxisLabel = new QLabel(QStringLiteral("裁剪轴"), card);
  clipAxisLabel->setObjectName(QStringLiteral("materialLabel"));
  clipAxisRow->addWidget(clipAxisLabel);

  clipAxisCombo = new QComboBox(card);
  clipAxisCombo->addItems({ QStringLiteral("X"), QStringLiteral("Y"), QStringLiteral("Z") });
  clipAxisRow->addWidget(clipAxisCombo, 1);
  registerModelControl(clipAxisCombo);
  layout->addLayout(clipAxisRow);

  clipPlaneSlider = new QSlider(Qt::Horizontal, card);
  clipPlaneSlider->setObjectName(QStringLiteral("materialSlider"));
  clipPlaneSlider->setRange(-100, 100);
  clipPlaneSlider->setValue(clipPlanePosition);
  layout->addWidget(clipPlaneSlider);
  registerModelControl(clipPlaneSlider);

  ui->inspectorLayout->insertWidget(4, card);

  connect(pickButton, &QPushButton::toggled, this, &MainWindow::togglePickMode);
  connect(measureButton, &QPushButton::toggled, this, &MainWindow::toggleMeasureMode);
  connect(clearMeasureButton, &QPushButton::clicked, this, &MainWindow::clearMeasurement);
  connect(clipPlaneButton, &QPushButton::toggled, this, &MainWindow::toggleClipPlane);
  connect(clipAxisCombo,
          qOverload<int>(&QComboBox::currentIndexChanged),
          this,
          &MainWindow::changeClipPlaneAxis);
  connect(clipPlaneSlider, &QSlider::valueChanged, this, &MainWindow::changeClipPlanePosition);
  connect(boxClipButton, &QPushButton::toggled, this, &MainWindow::toggleBoxClip);

  updateMeasurementUi();
}

void MainWindow::registerModelControl(QWidget* widget)
{
  if (widget != nullptr)
  {
    modelBoundControls.append(widget);
  }
}

void MainWindow::updateEmptyState(bool hasModel)
{
  emptyStateLabel->setVisible(!hasModel);
  setModelControlsEnabled(hasModel);

  if (!hasModel)
  {
    ui->fileNameValue->setText(QStringLiteral("未加载模型"));
    ui->formatValue->setText(QStringLiteral("--"));
    ui->pointsValue->setText(QStringLiteral("--"));
    ui->polysValue->setText(QStringLiteral("--"));
    ui->boundsMinValue->setText(QStringLiteral("--"));
    ui->boundsMaxValue->setText(QStringLiteral("--"));
    setLabelValue(surfaceAreaValueLabel, QStringLiteral("--"));
    setLabelValue(volumeValueLabel, QStringLiteral("--"));
    setLabelValue(centerValueLabel, QStringLiteral("--"));
    setLabelValue(sizeValueLabel, QStringLiteral("--"));
    setLabelValue(openEdgesValueLabel, QStringLiteral("--"));
    setLabelValue(nonManifoldValueLabel, QStringLiteral("--"));
    setLabelValue(pickedPointValueLabel, QStringLiteral("--"));
    setLabelValue(measureDistanceValueLabel, QStringLiteral("--"));
  }
}

void MainWindow::updateModelInfo(vtkPolyData* mesh, const QString& filePath)
{
  if (mesh == nullptr)
  {
    return;
  }

  double bounds[6] = { 0, 0, 0, 0, 0, 0 };
  mesh->GetBounds(bounds);

  const QFileInfo fileInfo(filePath);
  ui->fileNameValue->setText(fileInfo.fileName());
  ui->formatValue->setText(currentFormatLabel.isEmpty()
                               ? fileInfo.suffix().toUpper()
                               : currentFormatLabel);
  ui->pointsValue->setText(QString::number(mesh->GetNumberOfPoints()));
  ui->polysValue->setText(QString::number(mesh->GetNumberOfPolys()));
  ui->boundsMinValue->setText(formatTriple(bounds[0], bounds[2], bounds[4]));
  ui->boundsMaxValue->setText(formatTriple(bounds[1], bounds[3], bounds[5]));
  updateMetrics(mesh);
}

void MainWindow::updateMetrics(vtkPolyData* mesh)
{
  if (mesh == nullptr)
  {
    return;
  }

  ModelMetrics metrics;
  metrics.points = mesh->GetNumberOfPoints();
  metrics.polys = mesh->GetNumberOfPolys();
  mesh->GetBounds(metrics.bounds);
  metrics.size[0] = metrics.bounds[1] - metrics.bounds[0];
  metrics.size[1] = metrics.bounds[3] - metrics.bounds[2];
  metrics.size[2] = metrics.bounds[5] - metrics.bounds[4];

  if (mesh->GetNumberOfPoints() > 0)
  {
    vtkNew<vtkCenterOfMass> centerOfMass;
    centerOfMass->SetInputData(mesh);
    centerOfMass->SetUseScalarsAsWeights(false);
    centerOfMass->Update();
    centerOfMass->GetCenter(metrics.center);
  }

  if (mesh->GetNumberOfPolys() > 0)
  {
    vtkNew<vtkTriangleFilter> triangleFilter;
    triangleFilter->SetInputData(mesh);

    vtkNew<vtkPolyDataNormals> normals;
    normals->SetInputConnection(triangleFilter->GetOutputPort());
    normals->ConsistencyOn();
    normals->SplittingOff();
    normals->AutoOrientNormalsOn();
    normals->Update();

    vtkNew<vtkMassProperties> massProperties;
    massProperties->SetInputConnection(normals->GetOutputPort());
    massProperties->Update();
    metrics.surfaceArea = massProperties->GetSurfaceArea();
    metrics.volume = massProperties->GetVolume();

    vtkNew<vtkFeatureEdges> openEdgesFilter;
    openEdgesFilter->SetInputData(mesh);
    openEdgesFilter->BoundaryEdgesOn();
    openEdgesFilter->FeatureEdgesOff();
    openEdgesFilter->ManifoldEdgesOff();
    openEdgesFilter->NonManifoldEdgesOff();
    openEdgesFilter->ColoringOff();
    openEdgesFilter->Update();
    metrics.openEdges = openEdgesFilter->GetOutput()->GetNumberOfCells();

    vtkNew<vtkFeatureEdges> nonManifoldFilter;
    nonManifoldFilter->SetInputData(mesh);
    nonManifoldFilter->BoundaryEdgesOff();
    nonManifoldFilter->FeatureEdgesOff();
    nonManifoldFilter->ManifoldEdgesOff();
    nonManifoldFilter->NonManifoldEdgesOn();
    nonManifoldFilter->ColoringOff();
    nonManifoldFilter->Update();
    metrics.nonManifoldEdges = nonManifoldFilter->GetOutput()->GetNumberOfCells();
  }

  setLabelValue(surfaceAreaValueLabel, formatScalar(metrics.surfaceArea));
  setLabelValue(volumeValueLabel, formatScalar(metrics.volume));
  setLabelValue(centerValueLabel, formatTriple(metrics.center[0], metrics.center[1], metrics.center[2]));
  setLabelValue(sizeValueLabel, formatTriple(metrics.size[0], metrics.size[1], metrics.size[2]));
  setLabelValue(openEdgesValueLabel, QString::number(metrics.openEdges));
  setLabelValue(nonManifoldValueLabel, QString::number(metrics.nonManifoldEdges));
}

void MainWindow::openModel()
{
  const QString filePath = QFileDialog::getOpenFileName(
      this,
      QStringLiteral("打开三维模型"),
      QString(),
      supportedFileDialogFilter());

  if (!filePath.isEmpty())
  {
    loadModel(filePath);
  }
}

bool MainWindow::loadModel(const QString& filePath)
{
  debugTrace(QStringLiteral("loadModel:start:%1").arg(filePath));
  const QFileInfo fileInfo(filePath);
  if (!fileInfo.exists() || !fileInfo.isFile())
  {
    QMessageBox::warning(this,
                         QStringLiteral("加载失败"),
                         QStringLiteral("选择的文件不存在：\n%1")
                             .arg(fileInfo.absoluteFilePath()));
    return false;
  }

  QProgressDialog progress(QStringLiteral("正在导入模型..."),
                           QString(),
                           0,
                           4,
                           this);
  progress.setWindowModality(Qt::WindowModal);
  progress.setCancelButton(nullptr);
  progress.setMinimumDuration(0);
  progress.setAutoClose(true);

  auto advanceProgress = [&](int value, const QString& label) {
    progress.setValue(value);
    progress.setLabelText(label);
    QCoreApplication::processEvents();
  };

  advanceProgress(0, QStringLiteral("正在读取 %1...").arg(fileInfo.fileName()));

  vtkNew<vtkPolyData> importedMesh;
  QString formatLabel;
  QString errorMessage;
  if (!loadMeshFromFile(fileInfo.absoluteFilePath(), importedMesh, &formatLabel, &errorMessage))
  {
    debugTrace(QStringLiteral("loadModel:loadMeshFromFile failed:%1").arg(errorMessage));
    QMessageBox::warning(this,
                         QStringLiteral("加载失败"),
                         QStringLiteral("无法打开该模型。\n\n文件：%1\n原因：%2\n\n支持格式：%3")
                             .arg(fileInfo.absoluteFilePath(),
                                  errorMessage.isEmpty() ? QStringLiteral("未知错误")
                                                         : errorMessage,
                                  supportedFormatSummary()));
    showStatus(QStringLiteral("加载失败：%1").arg(fileInfo.fileName()));
    return false;
  }

  debugTrace(QStringLiteral("loadModel:loadMeshFromFile ok"));
  advanceProgress(1, QStringLiteral("正在清理拓扑..."));
  vtkSmartPointer<vtkPolyData> sanitizedMesh = sanitizeMesh(importedMesh);
  debugTrace(QStringLiteral("loadModel:sanitizeMesh points=%1 polys=%2")
                 .arg(sanitizedMesh != nullptr ? sanitizedMesh->GetNumberOfPoints() : -1)
                 .arg(sanitizedMesh != nullptr ? sanitizedMesh->GetNumberOfPolys() : -1));

  if (sanitizedMesh == nullptr || sanitizedMesh->GetNumberOfPoints() == 0)
  {
    QMessageBox::warning(this,
                         QStringLiteral("加载失败"),
                         QStringLiteral("文件读取成功，但其中没有可用的几何数据。"));
    showStatus(QStringLiteral("加载失败：%1").arg(fileInfo.fileName()));
    return false;
  }

  advanceProgress(2, QStringLiteral("正在构建分析数据..."));
  originalMesh = clonePolyData(sanitizedMesh);
  editableMesh = clonePolyData(sanitizedMesh);
  currentFilePath = fileInfo.absoluteFilePath();
  currentFormatLabel = formatLabel;
  clearTransientActors();

  advanceProgress(3, QStringLiteral("正在渲染场景..."));
  debugTrace(QStringLiteral("loadModel:before rebuildScene"));
  rebuildScene(true);
  debugTrace(QStringLiteral("loadModel:after rebuildScene"));
  updateModelInfo(editableMesh, currentFilePath);
  updateEmptyState(true);
  debugTrace(QStringLiteral("loadModel:after updateEmptyState"));

  advanceProgress(4, QStringLiteral("完成"));
  showStatus(QStringLiteral("已加载 %1（%2）").arg(fileInfo.fileName(), formatLabel));
  return true;
}

bool MainWindow::loadMeshFromFile(const QString& filePath,
                                  vtkPolyData* output,
                                  QString* formatLabel,
                                  QString* errorMessage)
{
  const QFileInfo fileInfo(filePath);
  const QString suffix = fileInfo.suffix().toLower();
  debugTrace(QStringLiteral("loadMeshFromFile:start suffix=%1 path=%2").arg(suffix, filePath));
  const std::string vtkPath = toVtkFilePath(fileInfo.absoluteFilePath());
  debugTrace(QStringLiteral("loadMeshFromFile:converted path"));

  if (suffix == QStringLiteral("obj"))
  {
    if (formatLabel != nullptr)
    {
      *formatLabel = QStringLiteral("OBJ");
    }

    debugTrace(QStringLiteral("loadMeshFromFile:obj before ctor"));
    vtkNew<vtkOBJReader> reader;
    debugTrace(QStringLiteral("loadMeshFromFile:obj after ctor"));
    reader->SetFileName(vtkPath.c_str());
    debugTrace(QStringLiteral("loadMeshFromFile:obj before update"));
    reader->Update();
    debugTrace(QStringLiteral("loadMeshFromFile:obj after update"));

    if (reader->GetErrorCode() != vtkErrorCode::NoError)
    {
      if (errorMessage != nullptr)
      {
        *errorMessage = vtkErrorToString(reader->GetErrorCode());
      }
      return false;
    }

    output->DeepCopy(reader->GetOutput());
    return true;
  }

  if (suffix == QStringLiteral("stl"))
  {
    if (formatLabel != nullptr)
    {
      *formatLabel = QStringLiteral("STL");
    }

    debugTrace(QStringLiteral("loadMeshFromFile:stl before ctor"));
    vtkNew<vtkSTLReader> reader;
    debugTrace(QStringLiteral("loadMeshFromFile:stl after ctor"));
    reader->SetFileName(vtkPath.c_str());
    debugTrace(QStringLiteral("loadMeshFromFile:stl before update"));
    reader->Update();
    debugTrace(QStringLiteral("loadMeshFromFile:stl after update"));

    if (reader->GetErrorCode() != vtkErrorCode::NoError)
    {
      if (errorMessage != nullptr)
      {
        *errorMessage = vtkErrorToString(reader->GetErrorCode());
      }
      return false;
    }

    output->DeepCopy(reader->GetOutput());
    return true;
  }

  if (suffix == QStringLiteral("ply"))
  {
    if (formatLabel != nullptr)
    {
      *formatLabel = QStringLiteral("PLY");
    }
    return parsePlyMesh(fileInfo.absoluteFilePath(), output, errorMessage);
  }

  if (suffix == QStringLiteral("vtk"))
  {
    if (formatLabel != nullptr)
    {
      *formatLabel = QStringLiteral("VTK");
    }

    vtkNew<vtkGenericDataObjectReader> reader;
    reader->SetFileName(vtkPath.c_str());
    reader->Update();

    if (reader->GetErrorCode() != vtkErrorCode::NoError)
    {
      if (errorMessage != nullptr)
      {
        *errorMessage = vtkErrorToString(reader->GetErrorCode());
      }
      return false;
    }

    vtkSmartPointer<vtkPolyData> converted = convertDataObjectToPolyData(reader->GetOutput(), errorMessage);
    if (converted == nullptr)
    {
      return false;
    }

    output->DeepCopy(converted);
    return true;
  }

  if (suffix == QStringLiteral("vtp"))
  {
    if (formatLabel != nullptr)
    {
      *formatLabel = QStringLiteral("VTP");
    }

    vtkNew<vtkXMLPolyDataReader> reader;
    reader->SetFileName(vtkPath.c_str());
    reader->Update();

    if (reader->GetErrorCode() != vtkErrorCode::NoError)
    {
      if (errorMessage != nullptr)
      {
        *errorMessage = vtkErrorToString(reader->GetErrorCode());
      }
      return false;
    }

    output->DeepCopy(reader->GetOutput());
    return true;
  }

  if (suffix == QStringLiteral("gltf") || suffix == QStringLiteral("glb"))
  {
    if (formatLabel != nullptr)
    {
      *formatLabel = suffix.toUpper();
    }

    vtkNew<vtkGLTFReader> reader;
    reader->SetFileName(vtkPath.c_str());
    reader->Update();

    if (reader->GetErrorCode() != vtkErrorCode::NoError)
    {
      if (errorMessage != nullptr)
      {
        *errorMessage = vtkErrorToString(reader->GetErrorCode());
      }
      return false;
    }

    vtkSmartPointer<vtkPolyData> converted =
        convertDataObjectToPolyData(reader->GetOutputDataObject(0), errorMessage);
    if (converted == nullptr)
    {
      return false;
    }

    output->DeepCopy(converted);
    return true;
  }

  if (errorMessage != nullptr)
  {
    *errorMessage = QStringLiteral("不支持的文件类型。支持格式：%1")
                        .arg(supportedFormatSummary());
  }
  return false;
}

void MainWindow::rebuildScene(bool resetCamera)
{
  debugTrace(QStringLiteral("rebuildScene:start"));
  clearExplodedActors();

  if (editableMesh == nullptr || editableMesh->GetNumberOfPoints() == 0)
  {
    debugTrace(QStringLiteral("rebuildScene:no editable mesh"));
    displayMesh = nullptr;
    mapper->SetInputDataObject(nullptr);
    actor->SetVisibility(0);
    refreshOverlayActors();
    return;
  }

  vtkSmartPointer<vtkPolyData> pipelineMesh = clonePolyData(editableMesh);

  if (smoothingEnabled && pipelineMesh->GetNumberOfPolys() > 0)
  {
    vtkNew<vtkSmoothPolyDataFilter> smoothFilter;
    smoothFilter->SetInputData(pipelineMesh);
    smoothFilter->SetNumberOfIterations(25);
    smoothFilter->SetRelaxationFactor(0.08);
    smoothFilter->FeatureEdgeSmoothingOff();
    smoothFilter->BoundarySmoothingOn();
    smoothFilter->Update();
    pipelineMesh = clonePolyData(smoothFilter->GetOutput());
  }

  if (pipelineMesh->GetNumberOfPolys() > 0)
  {
    vtkNew<vtkPolyDataNormals> normals;
    normals->SetInputData(pipelineMesh);
    normals->ConsistencyOn();
    normals->SplittingOff();
    normals->AutoOrientNormalsOn();
    normals->ComputePointNormalsOn();
    normals->Update();
    displayMesh = clonePolyData(normals->GetOutput());
  }
  else
  {
    displayMesh = clonePolyData(pipelineMesh);
  }

  debugTrace(QStringLiteral("rebuildScene:displayMesh points=%1 polys=%2")
                 .arg(displayMesh != nullptr ? displayMesh->GetNumberOfPoints() : -1)
                 .arg(displayMesh != nullptr ? displayMesh->GetNumberOfPolys() : -1));

  mapper->SetInputData(displayMesh);
  mapper->Update();
  actor->SetVisibility(1);
  actor->SetPickable(1);
  debugTrace(QStringLiteral("rebuildScene:mapper updated"));

  refreshOverlayActors();
  refreshExplodedView();
  debugTrace(QStringLiteral("rebuildScene:after overlays"));
  applyMaterial();
  debugTrace(QStringLiteral("rebuildScene:after applyMaterial"));

  if (orthographicProjection)
  {
    if (auto* camera = renderer->GetActiveCamera())
    {
      camera->SetParallelProjection(1);
    }
  }

  if (boxClipEnabled)
  {
    ensureBoxClipPlacement();
    if (boxWidget != nullptr)
    {
      boxWidget->SetEnabled(1);
    }
  }
  else
  {
    if (boxWidget != nullptr)
    {
      boxWidget->SetEnabled(0);
    }
  }

  updateClipPlane();

  if (resetCamera)
  {
    renderer->ResetCamera();
    if (auto* camera = renderer->GetActiveCamera())
    {
      camera->Zoom(1.15);
      camera->SetParallelProjection(orthographicProjection ? 1 : 0);
    }
  }

  renderer->ResetCameraClippingRange();
  debugTrace(QStringLiteral("rebuildScene:before renderIfSceneReady"));
  renderIfSceneReady();
  debugTrace(QStringLiteral("rebuildScene:after renderIfSceneReady"));
}

void MainWindow::refreshOverlayActors()
{
  if (displayMesh == nullptr || displayMesh->GetNumberOfPoints() == 0)
  {
    boundsActor->SetVisibility(0);
    openEdgesActor->SetVisibility(0);
    nonManifoldActor->SetVisibility(0);
    normalsActor->SetVisibility(0);
    return;
  }

  if (boundsVisible)
  {
    vtkNew<vtkOutlineFilter> outlineFilter;
    outlineFilter->SetInputData(displayMesh);
    outlineFilter->Update();
    boundsMapper->SetInputData(outlineFilter->GetOutput());
    boundsActor->SetVisibility(1);
  }
  else
  {
    boundsActor->SetVisibility(0);
  }

  if (openEdgesVisible && displayMesh->GetNumberOfPolys() > 0)
  {
    vtkNew<vtkFeatureEdges> edges;
    edges->SetInputData(displayMesh);
    edges->BoundaryEdgesOn();
    edges->FeatureEdgesOff();
    edges->ManifoldEdgesOff();
    edges->NonManifoldEdgesOff();
    edges->ColoringOff();
    edges->Update();
    openEdgesMapper->SetInputData(edges->GetOutput());
    openEdgesActor->SetVisibility(edges->GetOutput()->GetNumberOfCells() > 0);
  }
  else
  {
    openEdgesActor->SetVisibility(0);
  }

  if (nonManifoldVisible && displayMesh->GetNumberOfPolys() > 0)
  {
    vtkNew<vtkFeatureEdges> edges;
    edges->SetInputData(displayMesh);
    edges->BoundaryEdgesOff();
    edges->FeatureEdgesOff();
    edges->ManifoldEdgesOff();
    edges->NonManifoldEdgesOn();
    edges->ColoringOff();
    edges->Update();
    nonManifoldMapper->SetInputData(edges->GetOutput());
    nonManifoldActor->SetVisibility(edges->GetOutput()->GetNumberOfCells() > 0);
  }
  else
  {
    nonManifoldActor->SetVisibility(0);
  }

  if (normalsVisible && displayMesh->GetPointData() != nullptr &&
      displayMesh->GetPointData()->GetNormals() != nullptr &&
      displayMesh->GetNumberOfPoints() > 0)
  {
    vtkNew<vtkMaskPoints> maskPoints;
    maskPoints->SetInputData(displayMesh);
    maskPoints->RandomModeOff();
    maskPoints->SetOnRatio(std::max<vtkIdType>(1, displayMesh->GetNumberOfPoints() / 1500));

    vtkNew<vtkArrowSource> arrowSource;
    vtkNew<vtkGlyph3D> glyph;
    glyph->SetSourceConnection(arrowSource->GetOutputPort());
    glyph->SetInputConnection(maskPoints->GetOutputPort());
    glyph->OrientOn();
    glyph->SetVectorModeToUseNormal();
    glyph->SetScaleModeToScaleByVector();
    glyph->SetScaleFactor(std::max(0.001, currentModelDiagonal() * 0.04));
    glyph->Update();

    normalsMapper->SetInputData(glyph->GetOutput());
    normalsActor->SetVisibility(glyph->GetOutput()->GetNumberOfPoints() > 0);
  }
  else
  {
    normalsActor->SetVisibility(0);
  }

  updateMapperClipping();
}

void MainWindow::refreshExplodedView()
{
  clearExplodedActors();

  if (!explodeEnabled || explodeAmountPercent <= 0 || displayMesh == nullptr ||
      displayMesh->GetNumberOfCells() == 0)
  {
    actor->SetVisibility(1);
    actor->SetPickable(1);
    return;
  }

  vtkNew<vtkPolyDataConnectivityFilter> connectivity;
  connectivity->SetInputData(displayMesh);
  connectivity->SetExtractionModeToAllRegions();
  connectivity->ColorRegionsOn();
  connectivity->Update();

  const int regionCount = connectivity->GetNumberOfExtractedRegions();
  if (regionCount < 2)
  {
    actor->SetVisibility(1);
    actor->SetPickable(1);
    return;
  }

  double modelBounds[6] = { 0, 0, 0, 0, 0, 0 };
  displayMesh->GetBounds(modelBounds);
  double modelCenter[3] = { 0, 0, 0 };
  boundsCenter(modelBounds, modelCenter);
  const double explodeDistance = std::max(0.001, currentModelDiagonal() * 0.35) *
                                 (explodeAmountPercent / 100.0);

  actor->SetVisibility(0);
  actor->SetPickable(0);

  for (int regionIndex = 0; regionIndex < regionCount; ++regionIndex)
  {
    vtkNew<vtkPolyDataConnectivityFilter> regionFilter;
    regionFilter->SetInputData(displayMesh);
    regionFilter->SetExtractionModeToSpecifiedRegions();
    regionFilter->AddSpecifiedRegion(regionIndex);
    regionFilter->Update();

    vtkSmartPointer<vtkPolyData> regionData = clonePolyData(regionFilter->GetOutput());
    if (regionData == nullptr || regionData->GetNumberOfPoints() == 0)
    {
      continue;
    }

    double regionBounds[6] = { 0, 0, 0, 0, 0, 0 };
    regionData->GetBounds(regionBounds);
    double regionCenter[3] = { 0, 0, 0 };
    boundsCenter(regionBounds, regionCenter);

    double direction[3] = {
      regionCenter[0] - modelCenter[0],
      regionCenter[1] - modelCenter[1],
      regionCenter[2] - modelCenter[2]
    };

    double length = vtkMath::Norm(direction);
    if (length < 1e-6)
    {
      direction[0] = (regionIndex % 2 == 0) ? 1.0 : -1.0;
      direction[1] = (regionIndex % 3 == 0) ? 0.5 : -0.35;
      direction[2] = (regionIndex % 4 == 0) ? 0.25 : -0.2;
      length = vtkMath::Norm(direction);
    }

    direction[0] /= length;
    direction[1] /= length;
    direction[2] /= length;

    vtkNew<vtkTransform> transform;
    transform->Translate(direction[0] * explodeDistance,
                         direction[1] * explodeDistance,
                         direction[2] * explodeDistance);

    vtkNew<vtkTransformPolyDataFilter> transformedRegion;
    transformedRegion->SetInputData(regionData);
    transformedRegion->SetTransform(transform);
    transformedRegion->Update();

    vtkSmartPointer<vtkPolyDataMapper> regionMapper =
        vtkSmartPointer<vtkPolyDataMapper>::New();
    regionMapper->SetInputData(transformedRegion->GetOutput());
    regionMapper->ScalarVisibilityOff();

    vtkSmartPointer<vtkActor> regionActor = vtkSmartPointer<vtkActor>::New();
    regionActor->SetMapper(regionMapper);
    regionActor->SetPickable(1);
    applyMaterialToActor(regionActor);
    applyClippingToMapper(regionMapper);
    renderer->AddActor(regionActor);
    explodedActors.append(regionActor);
  }
}

void MainWindow::clearExplodedActors()
{
  for (vtkSmartPointer<vtkActor>& explodedActor : explodedActors)
  {
    if (explodedActor != nullptr)
    {
      renderer->RemoveActor(explodedActor);
    }
  }
  explodedActors.clear();
}

void MainWindow::clearTransientActors()
{
  pickedPointActor->SetVisibility(0);
  measureLineActor->SetVisibility(0);
  measurePointActorA->SetVisibility(0);
  measurePointActorB->SetVisibility(0);
  hasPickedPoint = false;
  measurementPointCount = 0;
  measuredDistance = 0.0;
  setLabelValue(pickedPointValueLabel, QStringLiteral("--"));
  setLabelValue(measureDistanceValueLabel, QStringLiteral("--"));
}

void MainWindow::updateMeasurementUi()
{
  if (measurementPointCount < 2)
  {
    setLabelValue(measureDistanceValueLabel,
                  measurementPointCount == 1
                      ? QStringLiteral("Pick the second point...")
                      : QStringLiteral("--"));
  }
  else
  {
    setLabelValue(measureDistanceValueLabel, formatScalar(measuredDistance));
  }

  if (!hasPickedPoint)
  {
    setLabelValue(pickedPointValueLabel, QStringLiteral("--"));
  }
}

void MainWindow::updateClipPlane()
{
  if (editableMesh == nullptr || editableMesh->GetNumberOfPoints() == 0)
  {
    return;
  }

  if (!clipPlaneEnabled)
  {
    updateMapperClipping();
    return;
  }

  double bounds[6] = { 0, 0, 0, 0, 0, 0 };
  editableMesh->GetBounds(bounds);

  double origin[3] = {
    0.5 * (bounds[0] + bounds[1]),
    0.5 * (bounds[2] + bounds[3]),
    0.5 * (bounds[4] + bounds[5])
  };
  double normal[3] = { 0.0, 0.0, 0.0 };
  normal[clipPlaneAxis] = 1.0;

  const double axisMin = bounds[clipPlaneAxis * 2];
  const double axisMax = bounds[clipPlaneAxis * 2 + 1];
  const double t = (clipPlanePosition + 100.0) / 200.0;
  origin[clipPlaneAxis] = axisMin + (axisMax - axisMin) * t;

  clipPlane->SetOrigin(origin);
  clipPlane->SetNormal(normal);
  updateMapperClipping();
}

void MainWindow::updateMapperClipping()
{
  applyClippingToMapper(mapper);
  applyClippingToMapper(boundsMapper);
  applyClippingToMapper(openEdgesMapper);
  applyClippingToMapper(nonManifoldMapper);
  applyClippingToMapper(normalsMapper);

  for (const vtkSmartPointer<vtkActor>& explodedActor : explodedActors)
  {
    if (explodedActor != nullptr)
    {
      applyClippingToMapper(vtkPolyDataMapper::SafeDownCast(explodedActor->GetMapper()));
    }
  }

  renderIfSceneReady();
}

void MainWindow::renderIfSceneReady()
{
  if (vtkWidget == nullptr || vtkWidget->renderWindow() == nullptr)
  {
    debugTrace(QStringLiteral("renderIfSceneReady:widget not ready"));
    return;
  }

  if (displayMesh == nullptr || displayMesh->GetNumberOfPoints() == 0)
  {
    debugTrace(QStringLiteral("renderIfSceneReady:no display mesh"));
    return;
  }

  debugTrace(QStringLiteral("renderIfSceneReady:before render"));
  vtkWidget->renderWindow()->Render();
  debugTrace(QStringLiteral("renderIfSceneReady:after render"));
}

void MainWindow::applyClippingToMapper(vtkPolyDataMapper* targetMapper)
{
  if (targetMapper == nullptr)
  {
    return;
  }

  targetMapper->RemoveAllClippingPlanes();

  if (clipPlaneEnabled)
  {
    targetMapper->AddClippingPlane(clipPlane);
  }

  if (boxClipEnabled && boxRepresentation != nullptr)
  {
    vtkNew<vtkPlanes> boxPlanes;
    boxRepresentation->GetPlanes(boxPlanes);
    for (int planeIndex = 0; planeIndex < 6; ++planeIndex)
    {
      vtkNew<vtkPlane> plane;
      boxPlanes->GetPlane(planeIndex, plane);
      targetMapper->AddClippingPlane(plane);
    }
  }
}

void MainWindow::updateBoxClipFromWidget()
{
  if (!boxClipEnabled)
  {
    updateMapperClipping();
    return;
  }

  updateMapperClipping();
  showStatus(QStringLiteral("框选裁剪范围已更新。"));
}

void MainWindow::ensureBoxClipPlacement()
{
  if (boxRepresentation == nullptr || displayMesh == nullptr || displayMesh->GetNumberOfPoints() == 0)
  {
    return;
  }

  double bounds[6] = { 0, 0, 0, 0, 0, 0 };
  displayMesh->GetBounds(bounds);
  boxRepresentation->PlaceWidget(bounds);
  boxRepresentation->Modified();
}

void MainWindow::applyTransformToEditableMesh(const double matrix[16], const QString& statusMessage)
{
  if (editableMesh == nullptr || editableMesh->GetNumberOfPoints() == 0)
  {
    return;
  }

  vtkNew<vtkMatrix4x4> vtkMatrix;
  for (int row = 0; row < 4; ++row)
  {
    for (int column = 0; column < 4; ++column)
    {
      vtkMatrix->SetElement(row, column, matrix[row * 4 + column]);
    }
  }

  vtkNew<vtkTransform> transform;
  transform->SetMatrix(vtkMatrix);

  vtkNew<vtkTransformPolyDataFilter> filter;
  filter->SetInputData(editableMesh);
  filter->SetTransform(transform);
  filter->Update();

  editableMesh = clonePolyData(filter->GetOutput());
  clearTransientActors();
  rebuildScene(true);
  updateModelInfo(editableMesh, currentFilePath);
  showStatus(statusMessage);
}

void MainWindow::applyMaterial()
{
  debugTrace(QStringLiteral("applyMaterial:start"));
  applyMaterialToActor(actor);
  for (const vtkSmartPointer<vtkActor>& explodedActor : explodedActors)
  {
    if (explodedActor != nullptr)
    {
      applyMaterialToActor(explodedActor);
    }
  }

  updateMapperClipping();
  debugTrace(QStringLiteral("applyMaterial:end"));
}

void MainWindow::applyMaterialToActor(vtkActor* targetActor)
{
  if (targetActor == nullptr)
  {
    return;
  }

  auto* property = targetActor->GetProperty();
  debugTrace(QStringLiteral("applyMaterialToActor:begin"));
  const double lightScale = currentLightIntensityPercent / 100.0;
  const double highlightScale = currentHighlightPercent / 100.0;

  property->SetColor(currentModelColor.redF(),
                     currentModelColor.greenF(),
                     currentModelColor.blueF());
  property->SetOpacity(currentOpacityPercent / 100.0);
  property->SetAmbient(std::min(0.45, 0.18 * lightScale));
  property->SetDiffuse(std::min(1.0, 0.82 * lightScale));
  property->SetSpecular(0.45 * highlightScale);
  property->SetSpecularPower(4.0 + 60.0 * highlightScale);
  property->SetPointSize(4.5f);

  const bool isPointCloud = displayMesh != nullptr &&
                            displayMesh->GetNumberOfPolys() == 0 &&
                            displayMesh->GetNumberOfVerts() > 0;

  if (isPointCloud)
  {
    property->SetRepresentationToPoints();
    property->EdgeVisibilityOff();
  }
  else if (wireframeMode)
  {
    property->SetRepresentationToWireframe();
    property->EdgeVisibilityOff();
    property->SetLineWidth(1.2f);
  }
  else
  {
    property->SetRepresentationToSurface();
    property->SetLineWidth(1.0f);
    property->SetEdgeColor(0.08, 0.13, 0.16);
    property->SetEdgeVisibility(edgeOverlayVisible ? 1 : 0);
  }
  debugTrace(QStringLiteral("applyMaterialToActor:end"));
}

void MainWindow::updateMaterialUi()
{
  if (colorPreview != nullptr)
  {
    colorPreview->setStyleSheet(
        QString("background-color: %1; border: 1px solid #7a8b99; border-radius: 12px;")
            .arg(currentModelColor.name(QColor::HexRgb)));
  }

  if (opacitySlider != nullptr)
  {
    const QSignalBlocker blocker(opacitySlider);
    opacitySlider->setValue(currentOpacityPercent);
  }

  if (lightIntensitySlider != nullptr)
  {
    const QSignalBlocker blocker(lightIntensitySlider);
    lightIntensitySlider->setValue(currentLightIntensityPercent);
  }

  if (highlightSlider != nullptr)
  {
    const QSignalBlocker blocker(highlightSlider);
    highlightSlider->setValue(currentHighlightPercent);
  }

  if (opacityValueLabel != nullptr)
  {
    opacityValueLabel->setText(QStringLiteral("%1%").arg(currentOpacityPercent));
  }

  if (lightIntensityValueLabel != nullptr)
  {
    lightIntensityValueLabel->setText(QStringLiteral("%1%").arg(currentLightIntensityPercent));
  }

  if (highlightValueLabel != nullptr)
  {
    highlightValueLabel->setText(QStringLiteral("%1%").arg(currentHighlightPercent));
  }
}

void MainWindow::setModelControlsEnabled(bool enabled)
{
  for (QWidget* widget : modelBoundControls)
  {
    if (widget != nullptr)
    {
      if (qobject_cast<QPushButton*>(widget) != nullptr)
      {
        widget->setEnabled(true);
        continue;
      }
      widget->setEnabled(enabled);
    }
  }
}

void MainWindow::applyPresetColor(const QColor& color, const QString& presetName)
{
  currentModelColor = color;
  updateMaterialUi();
  applyMaterial();
  showStatus(QStringLiteral("已应用颜色预设：%1").arg(presetName));
}

void MainWindow::setBackgroundGradient(double r1, double g1, double b1,
                                       double r2, double g2, double b2)
{
  renderer->GradientBackgroundOn();
  renderer->SetBackground(r1, g1, b1);
  renderer->SetBackground2(r2, g2, b2);
}

void MainWindow::showStatus(const QString& message)
{
  statusBar()->showMessage(message, 4500);
}

void MainWindow::setToolMode(ToolMode mode)
{
  toolMode = mode;

  if (pickButton != nullptr)
  {
    const QSignalBlocker blocker(pickButton);
    pickButton->setChecked(mode == ToolMode::PickPoint);
  }

  if (measureButton != nullptr)
  {
    const QSignalBlocker blocker(measureButton);
    measureButton->setChecked(mode == ToolMode::MeasureDistance);
  }

  switch (toolMode)
  {
    case ToolMode::Navigate:
      showStatus(QStringLiteral("当前为漫游模式。"));
      break;
    case ToolMode::PickPoint:
      showStatus(QStringLiteral("当前为点拾取模式，请在模型上单击一个点。"));
      break;
    case ToolMode::MeasureDistance:
      showStatus(QStringLiteral("当前为测距模式，请在模型上依次选择两个点。"));
      break;
  }
}

bool MainWindow::handleViewportClick(const QPoint& pos)
{
  if (displayMesh == nullptr || toolMode == ToolMode::Navigate)
  {
    return false;
  }

  vtkNew<vtkCellPicker> picker;
  picker->SetTolerance(0.0005);

  int renderWidth = 0;
  int renderHeight = 0;
  if (renderWindow != nullptr)
  {
    const int* renderSize = renderWindow->GetSize();
    if (renderSize != nullptr)
    {
      renderWidth = renderSize[0];
      renderHeight = renderSize[1];
    }
  }

  if (renderWidth <= 0 || renderHeight <= 0)
  {
    const qreal devicePixelRatio = vtkWidget->devicePixelRatioF();
    renderWidth = std::max(1, static_cast<int>(std::lround(vtkWidget->width() * devicePixelRatio)));
    renderHeight = std::max(1, static_cast<int>(std::lround(vtkWidget->height() * devicePixelRatio)));
  }

  const qreal scaleX = static_cast<qreal>(renderWidth) / std::max(1, vtkWidget->width());
  const qreal scaleY = static_cast<qreal>(renderHeight) / std::max(1, vtkWidget->height());
  const int vtkX = std::clamp(static_cast<int>(std::lround(pos.x() * scaleX)), 0, renderWidth - 1);
  const int vtkY =
      std::clamp(renderHeight - 1 - static_cast<int>(std::lround(pos.y() * scaleY)), 0, renderHeight - 1);
  if (picker->Pick(vtkX, vtkY, 0.0, renderer) == 0)
  {
    showStatus(QStringLiteral("没有拾取到有效点。"));
    return true;
  }

  double point[3] = { 0.0, 0.0, 0.0 };
  picker->GetPickPosition(point);

  if (toolMode == ToolMode::PickPoint)
  {
    updatePickedPoint(point);
  }
  else if (toolMode == ToolMode::MeasureDistance)
  {
    appendMeasurementPoint(point);
  }

  renderIfSceneReady();
  return true;
}

void MainWindow::updatePickedPoint(const double point[3])
{
  const double radius = std::max(0.001, currentModelDiagonal() * 0.012);

  vtkNew<vtkSphereSource> marker;
  marker->SetCenter(point);
  marker->SetRadius(radius);
  marker->SetThetaResolution(20);
  marker->SetPhiResolution(20);
  marker->Update();

  pickedPointMapper->SetInputData(marker->GetOutput());
  pickedPointActor->SetVisibility(1);

  pickedPoint[0] = point[0];
  pickedPoint[1] = point[1];
  pickedPoint[2] = point[2];
  hasPickedPoint = true;

  setLabelValue(pickedPointValueLabel, formatTriple(point[0], point[1], point[2]));
  showStatus(QStringLiteral("已拾取点：%1").arg(formatTriple(point[0], point[1], point[2])));
}

void MainWindow::appendMeasurementPoint(const double point[3])
{
  if (measurementPointCount >= 2)
  {
    clearMeasurement();
  }

  measurementPoints[measurementPointCount][0] = point[0];
  measurementPoints[measurementPointCount][1] = point[1];
  measurementPoints[measurementPointCount][2] = point[2];
  ++measurementPointCount;

  const double radius = std::max(0.001, currentModelDiagonal() * 0.011);
  vtkNew<vtkSphereSource> marker;
  marker->SetCenter(point);
  marker->SetRadius(radius);
  marker->SetThetaResolution(18);
  marker->SetPhiResolution(18);
  marker->Update();

  if (measurementPointCount == 1)
  {
    measurePointMapperA->SetInputData(marker->GetOutput());
    measurePointActorA->SetVisibility(1);
    measurePointActorB->SetVisibility(0);
    measureLineActor->SetVisibility(0);
    showStatus(QStringLiteral("已放置第一个测量点。"));
  }
  else
  {
    measurePointMapperB->SetInputData(marker->GetOutput());
    measurePointActorB->SetVisibility(1);

    vtkNew<vtkLineSource> line;
    line->SetPoint1(measurementPoints[0]);
    line->SetPoint2(measurementPoints[1]);
    line->Update();
    measureLineMapper->SetInputData(line->GetOutput());
    measureLineActor->SetVisibility(1);

    measuredDistance = std::sqrt(
        vtkMath::Distance2BetweenPoints(measurementPoints[0], measurementPoints[1]));
    showStatus(QStringLiteral("测量距离：%1").arg(formatScalar(measuredDistance)));
  }

  updateMeasurementUi();
}

void MainWindow::setLabelValue(QLabel* label, const QString& text)
{
  if (label != nullptr)
  {
    label->setText(text);
  }
}

bool MainWindow::hasLoadedModel() const
{
  return editableMesh != nullptr && editableMesh->GetNumberOfPoints() > 0;
}

double MainWindow::currentModelDiagonal() const
{
  if (displayMesh != nullptr && displayMesh->GetNumberOfPoints() > 0)
  {
    double bounds[6] = { 0, 0, 0, 0, 0, 0 };
    displayMesh->GetBounds(bounds);
    return boundsDiagonal(bounds);
  }

  if (editableMesh != nullptr && editableMesh->GetNumberOfPoints() > 0)
  {
    double bounds[6] = { 0, 0, 0, 0, 0, 0 };
    editableMesh->GetBounds(bounds);
    return boundsDiagonal(bounds);
  }

  return 1.0;
}

void MainWindow::onBoxWidgetInteraction(vtkObject*,
                                        unsigned long,
                                        void* clientData,
                                        void*)
{
  auto* window = static_cast<MainWindow*>(clientData);
  if (window != nullptr)
  {
    window->updateBoxClipFromWidget();
  }
}

void MainWindow::chooseModelColor()
{
  const QColor selectedColor = QColorDialog::getColor(
      currentModelColor, this, QStringLiteral("选择模型颜色"));

  if (!selectedColor.isValid())
  {
    return;
  }

  currentModelColor = selectedColor;
  updateMaterialUi();
  applyMaterial();
  showStatus(QStringLiteral("模型颜色已更新。"));
}

void MainWindow::changeModelOpacity(int value)
{
  currentOpacityPercent = value;
  updateMaterialUi();
  applyMaterial();
  showStatus(QStringLiteral("不透明度已调整为 %1%。").arg(value));
}

void MainWindow::changeLightIntensity(int value)
{
  currentLightIntensityPercent = value;
  updateMaterialUi();
  applyMaterial();
  showStatus(QStringLiteral("光照强度已调整为 %1%。").arg(value));
}

void MainWindow::changeHighlight(int value)
{
  currentHighlightPercent = value;
  updateMaterialUi();
  applyMaterial();
  showStatus(QStringLiteral("高光强度已调整为 %1%。").arg(value));
}

void MainWindow::resetMaterialAppearance()
{
  currentModelColor = defaultModelColor();
  currentOpacityPercent = DefaultOpacityPercent;
  currentLightIntensityPercent = DefaultLightIntensityPercent;
  currentHighlightPercent = DefaultHighlightPercent;
  updateMaterialUi();
  applyMaterial();
  showStatus(QStringLiteral("材质外观已重置。"));
}

void MainWindow::resetCamera()
{
  renderer->ResetCamera();
  if (auto* camera = renderer->GetActiveCamera())
  {
    camera->SetParallelProjection(orthographicProjection ? 1 : 0);
  }
  renderIfSceneReady();
  showStatus(QStringLiteral("相机已重置。"));
}

void MainWindow::setSurfaceMode()
{
  wireframeMode = false;
  if (surfaceModeButton != nullptr)
  {
    const QSignalBlocker blocker(surfaceModeButton);
    surfaceModeButton->setChecked(true);
  }
  if (wireframeModeButton != nullptr)
  {
    const QSignalBlocker blocker(wireframeModeButton);
    wireframeModeButton->setChecked(false);
  }
  applyMaterial();
  showStatus(QStringLiteral("当前显示模式：表面。"));
}

void MainWindow::setWireframeMode()
{
  wireframeMode = true;
  if (surfaceModeButton != nullptr)
  {
    const QSignalBlocker blocker(surfaceModeButton);
    surfaceModeButton->setChecked(false);
  }
  if (wireframeModeButton != nullptr)
  {
    const QSignalBlocker blocker(wireframeModeButton);
    wireframeModeButton->setChecked(true);
  }
  applyMaterial();
  showStatus(QStringLiteral("当前显示模式：线框。"));
}

void MainWindow::changeBackgroundPreset(int index)
{
  currentBackgroundPreset = index;
  switch (index)
  {
    case 0:
      setBackgroundGradient(0.06, 0.08, 0.11, 0.16, 0.21, 0.28);
      break;
    case 1:
      setBackgroundGradient(0.11, 0.10, 0.09, 0.28, 0.24, 0.18);
      break;
    case 2:
      setBackgroundGradient(0.09, 0.09, 0.10, 0.20, 0.20, 0.22);
      break;
    default:
      break;
  }

  renderIfSceneReady();
}

void MainWindow::centerModel()
{
  if (!hasLoadedModel())
  {
    showStatus(QStringLiteral("请先加载模型，再使用居中。"));
    return;
  }

  double bounds[6] = { 0, 0, 0, 0, 0, 0 };
  editableMesh->GetBounds(bounds);
  double center[3] = { 0, 0, 0 };
  boundsCenter(bounds, center);

  const double matrix[16] = {
    1.0, 0.0, 0.0, -center[0],
    0.0, 1.0, 0.0, -center[1],
    0.0, 0.0, 1.0, -center[2],
    0.0, 0.0, 0.0, 1.0
  };

  applyTransformToEditableMesh(matrix, QStringLiteral("模型已居中到原点。"));
}

void MainWindow::normalizeModel()
{
  if (!hasLoadedModel())
  {
    showStatus(QStringLiteral("请先加载模型，再使用归一化。"));
    return;
  }

  double bounds[6] = { 0, 0, 0, 0, 0, 0 };
  editableMesh->GetBounds(bounds);
  double center[3] = { 0, 0, 0 };
  boundsCenter(bounds, center);

  const double dx = bounds[1] - bounds[0];
  const double dy = bounds[3] - bounds[2];
  const double dz = bounds[5] - bounds[4];
  const double maxDimension = std::max({ dx, dy, dz });
  if (maxDimension <= std::numeric_limits<double>::epsilon())
  {
    return;
  }

  const double scale = 1.0 / maxDimension;
  const double matrix[16] = {
    scale, 0.0,   0.0,   -center[0] * scale,
    0.0,   scale, 0.0,   -center[1] * scale,
    0.0,   0.0,   scale, -center[2] * scale,
    0.0,   0.0,   0.0,   1.0
  };

  applyTransformToEditableMesh(matrix, QStringLiteral("模型已居中并完成统一归一化。"));
}

void MainWindow::alignModelToAxes()
{
  if (!hasLoadedModel() || editableMesh->GetNumberOfPoints() < 3)
  {
    showStatus(QStringLiteral("请先加载有效模型，再使用对齐坐标轴。"));
    return;
  }

  double center[3] = { 0.0, 0.0, 0.0 };
  vtkNew<vtkCenterOfMass> centerOfMass;
  centerOfMass->SetInputData(editableMesh);
  centerOfMass->SetUseScalarsAsWeights(false);
  centerOfMass->Update();
  centerOfMass->GetCenter(center);

  double covariance[3][3] = {
    { 0.0, 0.0, 0.0 },
    { 0.0, 0.0, 0.0 },
    { 0.0, 0.0, 0.0 }
  };

  for (vtkIdType pointIndex = 0; pointIndex < editableMesh->GetNumberOfPoints(); ++pointIndex)
  {
    double point[3] = { 0.0, 0.0, 0.0 };
    editableMesh->GetPoint(pointIndex, point);
    const double dx = point[0] - center[0];
    const double dy = point[1] - center[1];
    const double dz = point[2] - center[2];

    covariance[0][0] += dx * dx;
    covariance[0][1] += dx * dy;
    covariance[0][2] += dx * dz;
    covariance[1][0] += dy * dx;
    covariance[1][1] += dy * dy;
    covariance[1][2] += dy * dz;
    covariance[2][0] += dz * dx;
    covariance[2][1] += dz * dy;
    covariance[2][2] += dz * dz;
  }

  double eigenvalues[3] = { 0.0, 0.0, 0.0 };
  double eigenvectors[3][3] = {
    { 0.0, 0.0, 0.0 },
    { 0.0, 0.0, 0.0 },
    { 0.0, 0.0, 0.0 }
  };
  vtkMath::Diagonalize3x3(covariance, eigenvalues, eigenvectors);

  double axis0[3] = { eigenvectors[0][0], eigenvectors[1][0], eigenvectors[2][0] };
  double axis1[3] = { eigenvectors[0][1], eigenvectors[1][1], eigenvectors[2][1] };
  double axis2[3] = { 0.0, 0.0, 0.0 };
  vtkMath::Cross(axis0, axis1, axis2);
  const double referenceAxis[3] = { eigenvectors[0][2], eigenvectors[1][2], eigenvectors[2][2] };
  if (vtkMath::Dot(axis2, referenceAxis) < 0.0)
  {
    axis2[0] *= -1.0;
    axis2[1] *= -1.0;
    axis2[2] *= -1.0;
  }

  const double tx = -(axis0[0] * center[0] + axis0[1] * center[1] + axis0[2] * center[2]);
  const double ty = -(axis1[0] * center[0] + axis1[1] * center[1] + axis1[2] * center[2]);
  const double tz = -(axis2[0] * center[0] + axis2[1] * center[1] + axis2[2] * center[2]);

  const double matrix[16] = {
    axis0[0], axis0[1], axis0[2], tx,
    axis1[0], axis1[1], axis1[2], ty,
    axis2[0], axis2[1], axis2[2], tz,
    0.0,      0.0,      0.0,      1.0
  };

  applyTransformToEditableMesh(matrix, QStringLiteral("模型已对齐到主坐标轴。"));
}

void MainWindow::resetModelEdits()
{
  if (originalMesh == nullptr || originalMesh->GetNumberOfPoints() == 0)
  {
    showStatus(QStringLiteral("请先加载模型，再重置几何。"));
    return;
  }

  editableMesh = clonePolyData(originalMesh);
  clearTransientActors();
  rebuildScene(true);
  updateModelInfo(editableMesh, currentFilePath);
  showStatus(QStringLiteral("几何体已恢复为导入时的状态。"));
}

void MainWindow::toggleBounds(bool checked)
{
  boundsVisible = checked;
  refreshOverlayActors();
}

void MainWindow::toggleNormals(bool checked)
{
  normalsVisible = checked;
  refreshOverlayActors();
}

void MainWindow::toggleOpenEdges(bool checked)
{
  openEdgesVisible = checked;
  refreshOverlayActors();
}

void MainWindow::toggleNonManifold(bool checked)
{
  nonManifoldVisible = checked;
  refreshOverlayActors();
}

void MainWindow::toggleEdgeOverlay(bool checked)
{
  edgeOverlayVisible = checked;
  applyMaterial();
  showStatus(checked ? QStringLiteral("已开启网格边线显示。")
                     : QStringLiteral("已关闭网格边线显示。"));
}

void MainWindow::toggleOrthographic(bool checked)
{
  orthographicProjection = checked;
  if (auto* camera = renderer->GetActiveCamera())
  {
    camera->SetParallelProjection(checked ? 1 : 0);
  }
  renderIfSceneReady();
  showStatus(checked ? QStringLiteral("已开启正交投影。")
                     : QStringLiteral("已切换为透视投影。"));
}

void MainWindow::toggleSmoothing(bool checked)
{
  smoothingEnabled = checked;
  rebuildScene(false);
  showStatus(checked ? QStringLiteral("已开启平滑处理。")
                     : QStringLiteral("已关闭平滑处理。"));
}

void MainWindow::toggleExplode(bool checked)
{
  explodeEnabled = checked;
  rebuildScene(false);
  showStatus(checked ? QStringLiteral("已开启炸开视图。")
                     : QStringLiteral("已关闭炸开视图。"));
}

void MainWindow::changeExplodeAmount(int value)
{
  explodeAmountPercent = value;
  if (explodeEnabled)
  {
    rebuildScene(false);
  }
}

void MainWindow::togglePickMode(bool checked)
{
  if (checked && !hasLoadedModel())
  {
    const QSignalBlocker blocker(pickButton);
    pickButton->setChecked(false);
    showStatus(QStringLiteral("请先加载模型，再使用拾取点。"));
    return;
  }
  setToolMode(checked ? ToolMode::PickPoint : ToolMode::Navigate);
}

void MainWindow::toggleMeasureMode(bool checked)
{
  if (checked && !hasLoadedModel())
  {
    const QSignalBlocker blocker(measureButton);
    measureButton->setChecked(false);
    showStatus(QStringLiteral("请先加载模型，再使用测距。"));
    return;
  }
  setToolMode(checked ? ToolMode::MeasureDistance : ToolMode::Navigate);
}

void MainWindow::clearMeasurement()
{
  measurementPointCount = 0;
  measuredDistance = 0.0;
  measureLineActor->SetVisibility(0);
  measurePointActorA->SetVisibility(0);
  measurePointActorB->SetVisibility(0);
  updateMeasurementUi();
  showStatus(QStringLiteral("测量结果已清除。"));
  renderIfSceneReady();
}

void MainWindow::toggleClipPlane(bool checked)
{
  if (checked && !hasLoadedModel())
  {
    const QSignalBlocker blocker(clipPlaneButton);
    clipPlaneButton->setChecked(false);
    showStatus(QStringLiteral("请先加载模型，再使用裁剪平面。"));
    return;
  }
  clipPlaneEnabled = checked;
  updateClipPlane();
  showStatus(checked ? QStringLiteral("已开启裁剪平面。")
                     : QStringLiteral("已关闭裁剪平面。"));
}

void MainWindow::changeClipPlaneAxis(int index)
{
  clipPlaneAxis = std::clamp(index, 0, 2);
  updateClipPlane();
}

void MainWindow::changeClipPlanePosition(int value)
{
  clipPlanePosition = value;
  updateClipPlane();
}

void MainWindow::toggleBoxClip(bool checked)
{
  if (checked && !hasLoadedModel())
  {
    const QSignalBlocker blocker(boxClipButton);
    boxClipButton->setChecked(false);
    showStatus(QStringLiteral("请先加载模型，再使用框选裁剪。"));
    return;
  }
  boxClipEnabled = checked;
  if (checked)
  {
    ensureBoxClipPlacement();
    if (boxWidget != nullptr)
    {
      boxWidget->SetEnabled(1);
    }
  }
  else
  {
    if (boxWidget != nullptr)
    {
      boxWidget->SetEnabled(0);
    }
  }
  updateMapperClipping();
  showStatus(checked ? QStringLiteral("已开启交互式框选裁剪。")
                     : QStringLiteral("已关闭交互式框选裁剪。"));
}

void MainWindow::dragEnterEvent(QDragEnterEvent* event)
{
  if (!event->mimeData()->hasUrls())
  {
    return;
  }

  for (const QUrl& url : event->mimeData()->urls())
  {
    const QString suffix = QFileInfo(url.toLocalFile()).suffix().toLower();
    if (suffix == QStringLiteral("obj") || suffix == QStringLiteral("stl") ||
        suffix == QStringLiteral("ply") || suffix == QStringLiteral("vtk") ||
        suffix == QStringLiteral("vtp") || suffix == QStringLiteral("gltf") ||
        suffix == QStringLiteral("glb"))
    {
      event->acceptProposedAction();
      return;
    }
  }
}

void MainWindow::dropEvent(QDropEvent* event)
{
  if (!event->mimeData()->hasUrls())
  {
    return;
  }

  for (const QUrl& url : event->mimeData()->urls())
  {
    const QString localFile = url.toLocalFile();
    const QString suffix = QFileInfo(localFile).suffix().toLower();
    if ((suffix == QStringLiteral("obj") || suffix == QStringLiteral("stl") ||
         suffix == QStringLiteral("ply") || suffix == QStringLiteral("vtk") ||
         suffix == QStringLiteral("vtp") || suffix == QStringLiteral("gltf") ||
         suffix == QStringLiteral("glb")) &&
        loadModel(localFile))
    {
      event->acceptProposedAction();
      return;
    }
  }
}

bool MainWindow::eventFilter(QObject* watched, QEvent* event)
{
  if (watched == vtkWidget && event != nullptr && toolMode != ToolMode::Navigate)
  {
    if (event->type() == QEvent::MouseButtonPress)
    {
      auto* mouseEvent = static_cast<QMouseEvent*>(event);
      if (mouseEvent->button() == Qt::LeftButton && handleViewportClick(mouseEvent->position().toPoint()))
      {
        return true;
      }
    }
  }

  return QMainWindow::eventFilter(watched, event);
}
