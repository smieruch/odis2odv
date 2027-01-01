#include <QCoreApplication>
#include <QCommandLineParser>
#include <QTextStream>
#include <QByteArray>
#include <QFile>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonObject>
#include <QJsonArray>
#include <QMap>
#include <array>
#include <utility>
#include <cmath>
#include <optional>
#include <QStringList>
#include <QSaveFile>

//======================================================================
// Helper Types
//======================================================================

enum class EmptyPolicy { NotAllow, Allow };
enum class MissingPolicy { NotAllow, Allow };

//======================================================================
// Structs
//======================================================================

// any change in this struct requires changes in parseVariables
// and parseVariableAdditionalProperties
struct VariableDefinition {
  QString name;
  QString description;
  QString unitText;
  QString propertyID;
  
  QString targetColumn;
  QString unit;
  QString unitID;
  QString dataType;
  QString role;
  QString relatedColumn;
  QString qualityFlagScheme;

  std::optional<int> significantDigits;
};

// datasetProperties are stored in QMap<QString, QString> datasetProperties;
// let's put them together
struct DatasetDescription {
  QString type;
  QString name;
  QString schemaVersion;
  QString contentUrl;

  QMap<QString, QString> datasetProperties;
  QList<VariableDefinition> variables;
};

//
struct OutputColumn {
  QString targetColumn;
  QString odvLabel;
  QString role;
  qsizetype sourceColumnIndex = -1;
  QString valueType;
  std::optional<int> significantDigits;
  QString qualityFlagScheme = "ODV";
  QString comment;
};

//======================================================================
// Function Declarations
//======================================================================
bool parseJsonDocument(const QByteArray &data, QJsonObject &root,
                       QTextStream &errorOutput);

QByteArray readLocalFile(const QString &source,
                         QTextStream& errorOutput);

bool getString(const QJsonObject &object, const QString &key, QString& result,
                  QTextStream &errorOutput,
                  EmptyPolicy emptyPolicy = EmptyPolicy::NotAllow,
		  MissingPolicy missingPolicy = MissingPolicy::NotAllow);

QJsonObject getRequiredObject(const QJsonObject& object,
                              const QString& key,
                              QTextStream& errorOutput);

QJsonArray getRequiredArray(const QJsonObject& object,
                            const QString& key,
                            QTextStream& errorOutput);

bool parseDatasetProperties(const QJsonArray& properties,
			    QMap<QString, QString>& result,
			    QTextStream& errorOutput);

bool parseVariables(const QJsonArray& variables,
                    QList<VariableDefinition>& result,
                    QTextStream& errorOutput);

bool parseVariableAdditionalProperties(const QJsonArray& properties,
				       VariableDefinition& variable,
				       QTextStream& errorOutput);

bool parseDatasetDescription(const QJsonObject &root,
                             DatasetDescription &dataset,
                             QTextStream &errorOutput);
//======================================================================
// main
//======================================================================
int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName("odisodv");
    QCoreApplication::setApplicationVersion("0.1.0");

    //----------------------------------------------------------------------
    // command line parser object
    //----------------------------------------------------------------------
    QCommandLineParser parser;
    parser.setApplicationDescription("ODIS/ODV converter");
    parser.addHelpOption();
    parser.addVersionOption();

    parser.addPositionalArgument("command", "Command: inspect, convert, validate");
    parser.addPositionalArgument("source", "Input JSON-LD, ODV file, or URL");

    parser.addOption(QCommandLineOption("data-file",
                                        "Use specified data file instead of contentUrl",   
					"path"));

    QCommandLineOption outputFileOption(
					"output-file",
					"Path to the ODV output file",
					"file"
					);
    
    parser.addOption(outputFileOption);
 


    
    //read the command line arguments
    parser.process(app);
    
    //output object
    QTextStream out(stdout);

    // Check for --data-file option - store it for use in convert command                               
    QString dataFilePath = parser.value("data-file");
    bool useLocalDataFile = !dataFilePath.isEmpty();

    
    const QStringList args = parser.positionalArguments();
    
    if (args.isEmpty()) {
        out << "No command given.\n\n";
        parser.showHelp(1);
    }

    if (args.size() < 2) {
      out << "Missing source.\n\n";
      parser.showHelp(1);
    }

    const QString command = args.at(0);
    const QString source = args.at(1);
    //----------------------------------------------------------------------


    
    //----------------------------------------------------------------------
    // now we start processing, read file
    //----------------------------------------------------------------------
    const QByteArray data = readLocalFile(source, out);      
      
    if (data.isEmpty()) {
      return 1;
    }
    
    out << "Read local file:\n";
    out << source << "\n";
    out << "Loaded " << data.size() << " bytes\n";


    QJsonObject root;

    //check if it json and extract the root object
    if (!parseJsonDocument(data, root, out)) {
      return 1;
    }

    DatasetDescription dataset;

    if (!parseDatasetDescription(root, dataset, out)) {
      return 1;
    }
    

    //----------------------------------------------------------------------
    // first command inspect
    //----------------------------------------------------------------------
    if (command == "inspect") {

      out << "Valid JSON\n";
      out << "Top-level JSON object\n";
      out << "Number of properties: " << root.size() << "\n";
      

      out << "@type: " << dataset.type << "\n";
      out << "Name: " << dataset.name << "\n";
      out << "schemaVersion: " << dataset.schemaVersion << "\n";
      out << "Content Url: " << dataset.contentUrl << "\n";

      // Output the parsed variables
      for (const auto &variable : dataset.variables) {
        out << "Variable: " << variable.name << "\n"; 
        out << "  Description: " << variable.description << "\n";
        out << "  Unit Text: " << variable.unitText << "\n";
        out << "  Property ID: " << variable.propertyID << "\n";
        out << "  Target Column: " << variable.targetColumn << "\n";
        out << "  Unit: " << variable.unit << "\n";
	out << "  Unit ID: " << variable.unitID << "\n";
        out << "  Data Type: " << variable.dataType << "\n";
        out << "  Role: " << variable.role << "\n";
        out << "  Related Column: " << variable.relatedColumn << "\n";
        out << "  Quality Flag Scheme: " << variable.qualityFlagScheme << "\n";
	if (variable.significantDigits.has_value()) {
	  out << "  Significant Digits: "
	      << variable.significantDigits.value() << "\n";
	} else {
	  out << "  Significant Digits: not specified\n";
	}}
      
      return 0;
    } else if (command == "convert") {
      out << "Convert command\n";

      if (!useLocalDataFile) {
	out << "Downloading from contentUrl is not yet supported.\n";
	return 1;
      }

      out << "Using local data file: " << dataFilePath << "\n";

      //output
      const QString outputFilePath =
	parser.value(outputFileOption);
      
      if (outputFilePath.isEmpty()) {
	out << "Please specify --output-file\n";
	return 1;
      }
      
      out << "Output file: " << outputFilePath << "\n";
      //
      
      const QString columnSeparator =
	dataset.datasetProperties.value("columnSeparator");
      
      bool columnNameRowOk;
      bool dataStartRowOk;

      //those are strings in datasetProperties, thus toInt
      const int columnNameRow =
	dataset.datasetProperties.value("columnNameRow")
	.toInt(&columnNameRowOk);
      
      const int dataStartRow =
	dataset.datasetProperties.value("dataStartRow").toInt(&dataStartRowOk);

      //check all properties
      if (!columnNameRowOk || !dataStartRowOk ||
	  columnNameRow < 1 ||
	  dataStartRow <= columnNameRow ||
	  columnSeparator.isEmpty()) {
	
	out << "Invalid source table properties\n";
	return 1;
      }
      

      QFile sourceFile(dataFilePath);

      if (!sourceFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
	out << "Could not open source data file\n";
	out << sourceFile.errorString() << "\n";
	return 1;
      }

      QTextStream sourceStream(&sourceFile);


      qint64 lineNumber = 0;
      qint64 dataRowCount = 0;

      //Original column names in their physical order
      QStringList sourceColumnNames;
      //Lookup table connecting source names to indices
      //qsizetype is a signed int and returned by indexOf()
      QMap<QString, qsizetype> sourceColumnIndices;
      //Resolved conversion instructions in ODV output order
      QList<OutputColumn> outputColumns;
      //Map for the auxiliary columns, std and flags
      QMap<QString, QList<OutputColumn>> auxiliaryColumns;

      //Identifying known ODV metadata columns, for which we can infer role = meta.
      //Defining their conventional order in the generated ODV Spreadsheet.
      const QStringList coreMetadataColumns = {
	"Cruise",
	"Station",
	"Type",
	"yyyy-mm-ddThh:mm:ss.sss",
	"Longitude",
	"Latitude"
      };

      // if it exists take it, otherwise use "B"
      const QString stationType =
	dataset.datasetProperties.value("stationType", "B");


      bool hasTypeColumn = false;

      //open output file
      QSaveFile outputFile(outputFilePath);

      if (!outputFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
	out << "Could not open output file\n";
	out << outputFile.errorString() << "\n";
	return 1;
      }
      
      QTextStream outputStream(&outputFile);
      //
      // write top header
      outputStream << "//<Encoding>UTF-8</Encoding>\n";
      outputStream << "//<Version>ODV Spreadsheet V4.8</Version>\n";
      
      outputStream << "//<DataField>"
		   << dataset.datasetProperties.value("dataField")
		   << "</DataField>\n";
      
      outputStream << "//<DataType>"
		   << dataset.datasetProperties.value("dataType")
		   << "</DataType>\n";

      outputStream << "//\n";

      // meta and data vars
      
      const QMap<QString, QString> metaVariableTypes = {
	{"Cruise", "METACRUISE"},     {"Station", "METASTATION"},
	{"Type", "METATYPE"},         {"Longitude", "METALONGITUDE"},
	{"Latitude", "METALATITUDE"}, {"Project Name", "METAPROJECT"}};

      const QMap<QString, QString> coreMetadataValueTypes = {
	{"Cruise", "INDEXED_TEXT"},
	{"Station", "TEXT:21"},
	{"Type", "TEXT:2"},
	{"Longitude", "FLOAT"},
	{"Latitude", "FLOAT"}};
      
      const QMap<QString, QString> valueTypes = {
	{"Text", "INDEXED_TEXT"},
	{"Number", "FLOAT"}};

      const QString primaryVariableTargetColumn =
	dataset.datasetProperties.value("primaryVariableTargetColumn");
      
      //Streaming Loop
      while (!sourceStream.atEnd()) {

	const QString line = sourceStream.readLine();

        // This is a defensive check. isNull gives false for empty lines
	// Thus this is just an extra check and gives true for no line return
	if (line.isNull()) {
	  break;
	}

	//first line has number 1
	++lineNumber;

	// Read column names
	if (lineNumber == columnNameRow) {

	  sourceColumnNames = line.split(columnSeparator);
	  
          // Match variable definitions to source columns
	  //dataset.variables are the variablesMeasured from the json-ld
	  for (const auto &variable : dataset.variables) {

	    const auto columnIndex =
	      sourceColumnNames.indexOf(variable.name);
	    
	    if (columnIndex == -1) {
	      out << "Source column not found: "
		  << variable.name << "\n";
	      return 1;
	    }

            // store the resolved mapping
            // now we know the indices of the columns
            // it seems that we do not use that later?
	    // or maybe for the auxiliary vars, qc and std
            sourceColumnIndices.insert(variable.name, columnIndex);

	    // if this is a std or flag
	    if (variable.role == "quality" ||
		variable.role == "standardDeviation") {

	      OutputColumn column;

	      column.sourceColumnIndex = columnIndex;
	      column.role = variable.role;

	      
	      if (variable.role == "quality") {
		column.odvLabel = "QF";
		column.qualityFlagScheme = variable.qualityFlagScheme;
              }
	      if (variable.role == "standardDeviation") {
		column.odvLabel = "STANDARD_DEV";
	      }

              // now the auxiliaryColumns have key targetColumn of the
              // relatedColumn
	      // then we know where to put it, i.e. next to it
	      auxiliaryColumns[variable.relatedColumn].append(column);

	      continue;
	    }
	    //
	    
            // only independent variables that have a targetColumn
	    // thus not qc flags or std's
	    if (!variable.targetColumn.isEmpty()) {

              // variable from the json-ld, thus we are still
	      // in the order of the json-ld
	      QString odvLabel = variable.targetColumn;

	      // add unit
	      if (!variable.unit.isEmpty()) {
		odvLabel += " [" + variable.unit + "]";
	      }

	      // defined above
	      OutputColumn column;

	      column.targetColumn = variable.targetColumn;
	      column.odvLabel = odvLabel;
	      column.sourceColumnIndex = columnIndex;
	      column.comment = variable.description;
	      
	      // Determine the role
	      if (coreMetadataColumns.contains(variable.targetColumn)) {
		column.role = "meta";
	      } else {
		column.role = variable.role;
	      }

              // valueType
	      column.valueType =
		coreMetadataValueTypes.value(
					     variable.targetColumn,
					     valueTypes.value(variable.dataType)
					     );

	      // significantDigits
	      column.significantDigits = variable.significantDigits;
	      
              // we are still going through all the variableMeasured
	      // in the json-ld, thus append each column on outputColumns
	      outputColumns.append(column);

	      if (column.targetColumn == "Type") {
		hasTypeColumn = true;
	      }
	      
	      out << variable.name << " -> "
		  << odvLabel << "\n";
	    }
	    
	    //out << variable.name << " -> "
	      //<< columnIndex << "\n";
	  }

	  // if no Type column, create it
	  if (!hasTypeColumn) {
	    
	    if (stationType != "B" && stationType != "C") {
	      out << "Invalid stationType\n";
	      return 1;
	    }
	    
	    OutputColumn column;

	    column.targetColumn = "Type";
	    column.odvLabel = "Type";
	    column.role = "meta";
            // this outputcolumn has no source column
	    // thus add a virtual at the end of sourceColumnNames
            column.sourceColumnIndex = sourceColumnNames.size();

	    column.valueType = "TEXT:2";
	    
	    outputColumns.append(column);
	  }

	  
          QList<OutputColumn> orderedColumns;
          // Example: 1st coreMetadataColumns is Cruise
          // Second loop goes over the outputColumns
          // and e.g. the 5th outputcolumn is named ID
          // but mapped to Cruise in the json-ld
          // then it is added as the first entry to
          // orderedColumns and so on
          // thus just a reordering of outputColumns
	  // but now only the coreMetadataColumns
	  for (const auto &target : coreMetadataColumns) {
	    
	    for (const auto &column : outputColumns) {
	      
	      if (column.targetColumn == target) {
                orderedColumns.append(column);
		break;
	      }
	    }
          }

	  // now all other meta data as they appear in the json-ld
	  for (const auto &column : outputColumns) {

	    if (column.role == "meta" &&
		!coreMetadataColumns.contains(column.targetColumn)) {
	      
	      orderedColumns.append(column);
	    }
          }

          // finally data columns
	  for (const auto &column : outputColumns) {

	    if (column.role == "data") {
	      orderedColumns.append(column);
	    }
          }

          // check and replace list
	  if (orderedColumns.size() != outputColumns.size()) {
	    out << "Error ordering output columns\n";
	    return 1;
	  }

	  // update outputColumns
	  // put into order via orderedColumns and add aux vars
	  outputColumns.clear();

	  for (auto column : orderedColumns) {

	    //take removes the found items
	    const auto relatedColumns =
	      auxiliaryColumns.take(column.targetColumn);

	    for (const auto &relatedColumn : relatedColumns) {
	      
	      if (relatedColumn.role == "quality") {
		column.qualityFlagScheme =
		  relatedColumn.qualityFlagScheme;
	      }
	    }
	    
	    outputColumns.append(column);
	    //if aux columns, i.e. std and/or flags
	    //have been found, add
	    outputColumns.append(relatedColumns);
	  }
	  
	  //check if all aux columns have been used
	  if (!auxiliaryColumns.isEmpty()) {
	    out << "Unresolved relatedColumn: "
		<< auxiliaryColumns.firstKey() << "\n";
	    return 1;
	  }
	  
	  QStringList odvColumnNames;
	  bool firstDataVariable = true;
	  
	  for (const auto &column : outputColumns) {

	    // create column name line
            odvColumnNames.append(column.odvLabel);

	    // create header vars
	    const int significantDigits =
	      column.significantDigits.value_or(
						column.valueType == "FLOAT" ? 3 : 0
						);
	    
	    QString comment = column.comment.simplified();
	    comment.replace('"', '\'');
	    
	    
	    //create header vars
	    if (column.role == "meta" &&
		column.targetColumn != "yyyy-mm-ddThh:mm:ss.sss") {

	      const QString varType =
		metaVariableTypes.value(column.targetColumn, "METABASIC");


	      outputStream << "//<MetaVariable>"
			   << "label=\"" << column.odvLabel << "\" "
			   << "var_type=\"" << varType << "\" "
			   << "value_type=\"" << column.valueType << "\" "
			   << "qf_schema=\"" << column.qualityFlagScheme << "\" "
			   << "significant_digits=\"" << significantDigits << "\" "
			   << "comment=\"" << comment << "\""
			   << "</MetaVariable>\n";

	    } else if (column.role == "data") {

	      if (firstDataVariable) {
		outputStream << "//\n";
		firstDataVariable = false;
	      }
	      
	      const QString isPrimaryVariable =
		column.targetColumn == primaryVariableTargetColumn ? "T" : "F";

	      outputStream << "//<DataVariable>"
			   << "label=\"" << column.odvLabel << "\" "
			   << "value_type=\"" << column.valueType << "\" "
			   << "qf_schema=\"" << column.qualityFlagScheme << "\" "
			   << "significant_digits=\"" << significantDigits << "\" "
			   << "is_primary_variable=\"" << isPrimaryVariable << "\" "
			   << "comment=\"" << comment << "\" "
			   << "key_variable=\"\""
			   << "</DataVariable>\n";
	    }

	    
            out << column.sourceColumnIndex << " -> "
		<< column.odvLabel << " ("
		<< column.role << ")\n";
	  }



	  
	  const QString odvHeader = odvColumnNames.join("\t");

	  //write header to output file
	  outputStream << "//\n";
	  outputStream << odvHeader << "\n";
	  
	  out << "ODV column header:\n";
	  out << odvHeader << "\n";

	  // now continue in the while loop to the next line
	  continue;
        }
	//finished at lineNumber == columnnameRow

	// Skip rows before dataStartRow
	if (lineNumber < dataStartRow) {
	  continue;
	}

        // Process data rows

	QStringList sourceValues = line.split(columnSeparator);
	if (sourceValues.size() != sourceColumnNames.size()) {
	  out << "Invalid number of columns in line "
	      << lineNumber << "\n";
	  return 1;
	}

        // put station Type as last column, if it has been created as last
	// i.e. was not existing as a column
	if (!hasTypeColumn) {
	  sourceValues.append(stationType);
	}


	QStringList odvValues;

        // mapping of every line in the data file
        // actually putting the source coulumn entries
	// into the target order
	for (const auto &column : outputColumns) {

	  odvValues.append(
			   sourceValues.at(column.sourceColumnIndex)
			   );
	}
	
	const QString odvRow = odvValues.join("\t");

	//write data row to output file
	outputStream << odvRow << "\n";
	
        ++dataRowCount;
	
	if (dataRowCount == 1) {
	  out << "First ODV data row:\n";
	  out << odvRow << "\n";
	}
	
      }

      //check source file
      if (sourceFile.error() != QFileDevice::NoError) {
	out << "Error reading source data file\n";
	out << sourceFile.errorString() << "\n";
	return 1;
      }

      if (sourceColumnNames.isEmpty()) {
	out << "Source column names not found\n";
	return 1;
      }

      out << "Number of source columns: "
	  << sourceColumnNames.size() << "\n";


      // check output file
      outputStream.flush();
      
      if (outputStream.status() != QTextStream::Ok) {
	out << "Error writing output file\n";
	return 1;
      }
      
      if (!outputFile.commit()) {
	out << "Could not save output file\n";
	out << outputFile.errorString() << "\n";
	return 1;
      }
      
      out << "Number of data rows: " << dataRowCount << "\n";
      
      out << "Number of lines: " << lineNumber << "\n";
      
      
      return 0;
    }
    else if (command == "validate") {
      out << "Command not yet implemented: " << command << "\n";
      return 1;
    }
    else {
      out << "Unknown command: " << command << "\n\n";
      parser.showHelp(1);
    }



    
    return 0;
    
}



//======================================================================
// Helper Functions
//======================================================================


//----------------------------------------------------------------------
// parseJsonDocument()
//
// Parses a JSON document from raw bytes.
//
// The function verifies that
//   - the input contains valid JSON, and
//   - the JSON root is an object.
//
// Responsibility:
//     raw JSON bytes -> validated QJsonObject
//----------------------------------------------------------------------
bool parseJsonDocument(const QByteArray &data, QJsonObject &root,
                       QTextStream &errorOutput)
{
  //check if it is JSON
  QJsonParseError parseError;
  
  const QJsonDocument document = QJsonDocument::fromJson(data, &parseError);
  
  if (parseError.error != QJsonParseError::NoError) {
    errorOutput << "Invalid JSON:\n";
    errorOutput << parseError.errorString() << "\n";
    errorOutput << "Offset: " << parseError.offset << "\n";
    return false;
  }

  //check if it is an object
  if (!document.isObject()) {
    errorOutput << "JSON root is not an object.\n";
    return false;
  }

  //get JSON root object, i.e. all
  root = document.object();


  return true;

}


//----------------------------------------------------------------------
// readLocalFile()
//
// Opens a local file, reads its complete contents into a QByteArray,
// and reports file I/O errors.
//
// Responsibility:
//     local file -> raw bytes
//----------------------------------------------------------------------
QByteArray readLocalFile(const QString& source, QTextStream& errorOutput)
{
  QFile file(source);
  
  if (!file.open(QIODevice::ReadOnly)) {
    errorOutput << "Could not open source:\n";
    errorOutput << source << "\n";
    errorOutput << "Reason: " << file.errorString() << "\n";
    return {};
  }
  
  return file.readAll();
}


//----------------------------------------------------------------------
// getString()
//
// Reads a string property.
//
// The function verifies that the property
//   - exists,
//   - is a JSON string, and
//   - is non-empty unless EmptyPolicy::Allow is specified.
//   - is non-missing unless MissingPolicy::Allow is specified.
//
// Responsibility:
//     JSON object -> validated QString
//----------------------------------------------------------------------
bool getString(const QJsonObject &object, const QString &key, QString& result,
                  QTextStream &errorOutput,
	       EmptyPolicy emptyPolicy, 
	       MissingPolicy missingPolicy)
{
    const QJsonValue value = object.value(key);

    if (value.isUndefined()) {
      if (missingPolicy == MissingPolicy::NotAllow){
        errorOutput << "Missing required property: " << key << "\n";
	return false;
      }
      result.clear();
      return true;
    }

    if (!value.isString()) {
        errorOutput << "Property is not a string: " << key << "\n";
	return false;
    }

    const QString text = value.toString();

    if (emptyPolicy == EmptyPolicy::NotAllow && text.isEmpty()) {
        errorOutput << "Property is an empty string: " << key << "\n";
	return false;
    }

    result = text;
    return true;
}


//----------------------------------------------------------------------
// getRequiredObject()
//
// Reads a mandatory object property from a JSON object.
//
// The function verifies that the property
//   - exists, and
//   - is a JSON object.
//
// Responsibility:
//     JSON object -> validated QJsonObject
//----------------------------------------------------------------------
QJsonObject getRequiredObject(const QJsonObject& object,
                              const QString& key,
                              QTextStream& errorOutput)
{
    const QJsonValue value = object.value(key);

    if (value.isUndefined()) {
      errorOutput << "Missing required property: "
		  << key
		  << "\n";
      
      return QJsonObject();
    }

    if (!value.isObject()) {
      errorOutput << "Property is not a JSON object: "
		  << key
		  << "\n";
      
      return QJsonObject();
    }
    
    return value.toObject();
}


//----------------------------------------------------------------------
// getRequiredArray()
//
// Reads a mandatory array property from a JSON object.
//
// The function verifies that the property
//   - exists, and
//   - is a JSON array.
//
// Responsibility:
//     JSON object -> validated QJsonArray
//----------------------------------------------------------------------

QJsonArray getRequiredArray(const QJsonObject& object,
                            const QString& key,
                            QTextStream& errorOutput)
{
    const QJsonValue value = object.value(key);

    if (value.isUndefined()) {
        errorOutput << "Missing required property: "
                    << key
                    << "\n";
        return QJsonArray();
    }

    if (!value.isArray()) {
        errorOutput << "Property is not a JSON array: "
                    << key
                    << "\n";
	return QJsonArray();
    }

    return value.toArray();
}




//======================================================================
// Parsing Functions
//======================================================================


bool parseDatasetDescription(const QJsonObject &root,
                             DatasetDescription &dataset,
                             QTextStream &errorOutput)
{
  // Parse basic dataset metadata
  if (!getString(root, "@type", dataset.type, errorOutput)) {
    return false;
  }

  if (!getString(root, "name", dataset.name, errorOutput)) {
    return false;
  }

  if (!getString(root, "schemaVersion",
                 dataset.schemaVersion, errorOutput)) {
    return false;
  }

  // Parse distribution
  const QJsonArray distribution =
    getRequiredArray(root, "distribution", errorOutput);

  if (distribution.isEmpty()) {
    return false;
  }

  const QJsonValue firstDistribution = distribution.at(0);

  if (!firstDistribution.isObject()) {
    errorOutput << "First distribution entry is not a JSON object\n";
    return false;
  }

  const QJsonObject dataDownload = firstDistribution.toObject();

  if (!getString(dataDownload, "contentUrl",
                 dataset.contentUrl, errorOutput)) {
    return false;
  }

  // Parse dataset-level additionalProperty
  const QJsonArray additionalProperty =
    getRequiredArray(root, "additionalProperty", errorOutput);

  if (additionalProperty.isEmpty()) {
    return false;
  }

  if (!parseDatasetProperties(additionalProperty,
                              dataset.datasetProperties,
                              errorOutput)) {
    return false;
  }

  // Parse variableMeasured
  const QJsonArray variableMeasured =
    getRequiredArray(root, "variableMeasured", errorOutput);

  if (variableMeasured.isEmpty()) {
    return false;
  }

  if (!parseVariables(variableMeasured,
                      dataset.variables,
                      errorOutput)) {
    return false;
  }

  return true;
}

//---------------------------------------------------------------------
// parseDatasetProperties()
//
// Inspects the dataset-level additionalProperty array.
//
// Responsibility:
//     additionalProperty array -> validated property names
//---------------------------------------------------------------------
bool parseDatasetProperties(const QJsonArray& properties,
			    QMap<QString, QString>& result,
                              QTextStream& errorOutput)
{
    for (const QJsonValue& value : properties) {
        if (!value.isObject()) {
            errorOutput << "Dataset additionalProperty entry is not a JSON object\n";
            return false;
        }

        const QJsonObject propertyObject = value.toObject();

        QString propertyName;
        if (!getString(propertyObject, "name", propertyName, errorOutput, EmptyPolicy::NotAllow, MissingPolicy::NotAllow)) {
            return false;
        }

	// Handle special integer properties                                                                                                                                                    
        if (propertyName == "columnNameRow" || propertyName == "dataStartRow") {                                                                                                                
	  const QJsonValue propertyValue = propertyObject.value("value");                                                                                                                     
                                                                                                                                                                                                
            // Check if value is a number (integer)                                                                                                                                             
            if (!propertyValue.isDouble()) { // JSON numbers are doubles in Qt                                                                                                                  
                errorOutput << "Property '" << propertyName << "' must be a number\n";                                                                                                          
                return false;                                                                                                                                                                   
            }                                                                                                                                                                                   
                                                                                                                                                                                                
            double doubleValue = propertyValue.toDouble();                                                                                                                                      
            // Check if it's actually an integer (no decimal part)                                                                                                                              
            if (doubleValue != std::floor(doubleValue)) {                                                                                                                                       
                errorOutput << "Property '" << propertyName << "' must be an integer\n";                                                                                                        
                return false;                                                                                                                                                                   
            }                                                                                                                                                                                   
                                                                                                                                                                                                
            int intValue = static_cast<int>(doubleValue);                                                                                                                                       
                                                                                                                                                                                                
            // Check minimum value                                                                                                                                                              
            if (intValue < 1) {                                                                                                                                                                 
                errorOutput << "Property '" << propertyName << "' must be >= 1\n";                                                                                                              
                return false;                                                                                                                                                                   
            }

	    // Validate optional stationType property
	    if (propertyName == "stationType") {
	      if (propertyValue != "B" && propertyValue != "C") {
		errorOutput << "stationType must be B or C\n";
		return false;
	      }
	    }
            
            // Store as string in the map (since that's what the current code expects)                                                                                                          
            // But we could also store them in a separate integer map if preferred                                                                                                              
            result.insert(propertyName, QString::number(intValue));
	    errorOutput << "Dataset property: " << propertyName << " = " << intValue << "\n";
	} else {                                                                                                                                                                                
	  // For all other properties, use existing getString logic         
	  QString propertyValue;
	  if (!getString(propertyObject, "value", propertyValue, errorOutput, EmptyPolicy::Allow, MissingPolicy::Allow)) {
            return false;
	  }
	  result.insert(propertyName, propertyValue);
	  errorOutput << "Dataset property: " << propertyName << " = " << propertyValue << "\n";
	}
	
        
        
    }

    return true;
}

//---------------------------------------------------------------------
// parseVariables()
//
// Inspects the variableMeasured array.
//
// Responsibility:
//     variableMeasured array -> validated VariableDefinition
//---------------------------------------------------------------------
bool parseVariables(const QJsonArray& variables,
                    QList<VariableDefinition>& result,
                    QTextStream& errorOutput)
{
    for (const QJsonValue& value : variables) {
        if (!value.isObject()) {
            errorOutput << "Variable entry is not a JSON object\n";
            return false;
        }

        const QJsonObject variableObject = value.toObject();

        VariableDefinition variable;

        if (!getString(variableObject, "name", variable.name, errorOutput, EmptyPolicy::NotAllow, MissingPolicy::NotAllow)) {
            return false;
        }

        if (!getString(variableObject, "description", variable.description, errorOutput, EmptyPolicy::NotAllow, MissingPolicy::NotAllow)) {
            return false;
        }

        if (!getString(variableObject, "unitText", variable.unitText, errorOutput, EmptyPolicy::Allow, MissingPolicy::Allow)) {
            return false;
        }

        if (!getString(variableObject, "propertyID", variable.propertyID, errorOutput, EmptyPolicy::Allow, MissingPolicy::Allow)) {
            return false;
        }

        // now for every variable go through the addtionalProperties
	const QJsonArray additionalProperties =
	  getRequiredArray(variableObject, "additionalProperty", errorOutput);
	
        if (!parseVariableAdditionalProperties(additionalProperties,
                                               variable,
                                               errorOutput)) {
          errorOutput << "Error in parseVariableAdditionalProperties\n";
          errorOutput << "While parsing variable: " << variable.name << "\n";
          return false;
        }

        // variable is changed in parseVariableAdditionalProperties
        // and initiated new in every iteration, thus append to result
        result.append(variable);
        
    }

    return true;
}


bool parseVariableAdditionalProperties(const QJsonArray& properties,
				       VariableDefinition& variable,
				       QTextStream& errorOutput)
{

  for (const QJsonValue& propertyValue : properties) {
    if (!propertyValue.isObject()) {
      errorOutput << "Variable additionalProperty entry is not a JSON object\n";
      return false;
    }

    const QJsonObject propertyObject = propertyValue.toObject();

    QString propertyName;
    QString propertyValueString;

    if (!getString(propertyObject, "name",
                   propertyName, errorOutput)) {
      return false;
    }

    // check significantDigits
    if (propertyName == "significantDigits") {
      const QJsonValue value = propertyObject.value("value");

      if (!value.isDouble()) {
	errorOutput << "significantDigits must be a number\n";
	return false;
      }

      const int digits = value.toInt(-1);

      if (digits < 0) {
	errorOutput << "significantDigits must be a "
	  "non-negative integer\n";
	return false;
      }

      variable.significantDigits = digits;

      continue;
    }
    
    if (!getString(propertyObject, "value",
                   propertyValueString, errorOutput,
                   EmptyPolicy::Allow)) {
      return false;
    }

    // now assign to the correct struct member
    if (propertyName == "targetColumn") {
      variable.targetColumn = propertyValueString;
    }
    else if (propertyName == "unit") {
      variable.unit = propertyValueString;
    }
    else if (propertyName == "unitID") {
      variable.unitID = propertyValueString;
    }
    else if (propertyName == "dataType") {
      variable.dataType = propertyValueString;
    }
    else if (propertyName == "role") {
      variable.role = propertyValueString;
    }
    else if (propertyName == "relatedColumn") {
      variable.relatedColumn = propertyValueString;
    }
    else if (propertyName == "qualityFlagScheme") {
      variable.qualityFlagScheme = propertyValueString;
    }
  }

  return true;
}
