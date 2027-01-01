# ODIS2ODV Development Notes

## Project Goal

Develop **`odisodv`**, a bidirectional Qt/C++ console application for
converting between **ODIS JSON-LD** and **ODV Generic Spreadsheet**.

Besides implementing the converter, the project is also used to learn
**modern C++** and the **Qt framework**. The implementation therefore
proceeds in small, well-understood steps while discussing design
decisions and software architecture.

------------------------------------------------------------------------

# General Principles

## Architecture

-   One executable: `odisodv`
-   Commands: `inspect`, `validate`, `convert`
-   Bidirectional converter from the beginning.
-   Internal format-independent data model.
-   Small incremental development steps.
-   Refactor only when the code naturally asks for it.
-   Prefer Qt classes where appropriate.
-   Use standard C++ where it is clearly the better solution.

------------------------------------------------------------------------

# Teaching Philosophy

The project also serves as a structured introduction to modern C++.

Focus on understanding

-   why an API is designed the way it is,
-   ownership and object lifetime,
-   software architecture,
-   Qt design principles,
-   modern C++ idioms.

Do not simply implement code. Discuss the design first and implement
afterwards.

------------------------------------------------------------------------

# Current Architecture

The first end-to-end JSON-LD → ODV conversion is working (2027-01-01).

```text
main()
│
├── parse command line (inspect / convert / validate)
├── read local JSON-LD
├── parseJsonDocument()
├── parseDatasetDescription()
│   ├── parseDatasetProperties()
│   └── parseVariables()
│       └── parseVariableAdditionalProperties()
│
├── inspect: report parsed dataset and variable definitions
├── validate: planned metadata and source-data validation
└── convert
    ├── open local source and QSaveFile destination
    ├── read source column names
    ├── resolve source-column indices and build OutputColumn list
    ├── generate virtual Type if no explicit mapping exists
    ├── order core metadata / other metadata / data variables
    ├── attach QF and STANDARD_DEV to their related main variable
    ├── write dataset header, variable definitions and column names
    ├── read, split, check and map each individual data row
    └── flush and commit output on success
```

The internal metadata model consists of:

-   `DatasetDescription`: dataset identity, distribution content URL,
    dataset properties and variable definitions.
-   `VariableDefinition`: exact source name, descriptive and semantic
    properties, mapping role, target name, unit, dataType, auxiliary
    relationship, quality scheme, optional significantDigits.
-   `OutputColumn`: prepared ODV column label, target name, role, source
    index and header attributes (valueType, significantDigits,
    qualityFlagScheme and comment).

The output-column list is the central representation shared between header
generation and row conversion. Source indices refer to real source columns
or explicitly generated virtual source columns.

------------------------------------------------------------------------

# Current Status

Completed

-   Qt console application, CMake project, Qt Creator and Emacs/clangd
    development workflow.
-   CLI and local JSON-LD loading; syntax/root-object checks and the
    `inspect` command.
-   Parsing of dataset properties and variable definitions.
-   Inspection of optional `significantDigits`; parsing errors return
    `false` from boolean helpers.
-   Conversion of locally supplied, simple delimiter-separated data files.
-   Configurable columnNameRow, dataStartRow and columnSeparator.
-   Exact source header matching and indexed output-column mapping.
-   Deterministic output order, automatic Type fallback, auxiliary columns
    and complete ODV Spreadsheet V4.8 header generation.
-   Tab-separated, row-by-row output via QSaveFile.
-   Successful import and visualization in ODV of the first test spreadsheet.

Not yet implemented

-   Dedicated `validate` command and complete metadata/data validation.
-   Remote JSON-LD download and automatic source retrieval from contentUrl.
-   Robust quoted CSV parsing and full special-character/header handling.
-   Timestamp assembly and timezone normalization.
-   Normalization of non-empty fillValue markers.
-   Explicit ODV key-variable associations, unit conversion and reverse
    ODV → JSON-LD conversion.

------------------------------------------------------------------------

# Current Helper Functions

```cpp
QByteArray readLocalFile(...)
bool parseJsonDocument(...)
bool getString(...)
QJsonObject getRequiredObject(...)
QJsonArray getRequiredArray(...)
bool parseDatasetDescription(...)
bool parseDatasetProperties(...)
bool parseVariables(...)
bool parseVariableAdditionalProperties(...)
```

JSON parsing and metadata extraction are separated from the conversion
branch. `getString()` supports explicit empty/missing-property policies.
Full schema validation is provided separately by the Python validation
tool; a successful parse is not equivalent to full validation.

------------------------------------------------------------------------

# High-Level Roadmap

1.  Command Line Interface — completed
2.  Local resource loading — completed; remote loading open
3.  JSON inspection — completed
4.  DatasetDescription and VariableDefinition — completed
5.  Source table reader and indexed mapping — completed (simple delimiter)
6.  Local JSON-LD → ODV Spreadsheet — first end-to-end milestone completed
7.  Metadata and source-table validation — next major development stage
8.  Timestamp assembly, missing values, quoting and remote sources
9.  Test real datasets (HOT, other ODIS providers, large files)
10. Optional semantic key-variable associations and ODV → JSON-LD

------------------------------------------------------------------------

# Development Journal

## Milestone 3 -- JSON Inspection

### Goal

Learn Qt's JSON API and understand the structure of ODIS JSON-LD before
introducing higher-level abstractions.

### Implemented

-   `readLocalFile()`
-   `getRequiredString()`
-   `getRequiredObject()`
-   `getRequiredArray()`
-   inspection of `distribution`
-   inspection of the first `DataDownload`
-   inspection of `distribution.contentUrl`

### Design Decisions

-   Separate loading from parsing.
-   Separate parsing from validation.
-   Introduce helper functions only after repeated patterns emerge.
-   Keep helper functions focused on a single responsibility.
-   Follow the JSON-LD hierarchy in the code.
-   Keep variable names aligned with schema.org terminology.

### Qt Concepts Learned

-   `QJsonDocument`
-   `QJsonObject`
-   `QJsonArray`
-   `QJsonValue`
-   `isObject()`
-   `isArray()`
-   `toObject()`
-   `toArray()`

### Modern C++ Concepts

-   references
-   const references
-   object lifetime
-   helper-function design

### Debugging Techniques

-   Print `QJsonObject` and `QJsonArray` using
    `QJsonDocument::toJson()`.
-   Use Emacs `M-.` and `M-,` to navigate code.
-   Inspect intermediate JSON objects instead of guessing.
-   Read compiler diagnostics before changing code.

### Lessons Learned

-   A `QJsonArray` always returns `QJsonValue` elements.
-   `QJsonValue` is the generic wrapper around all JSON types.
-   `toObject()` converts a known object value into a `QJsonObject`.
-   JSON property names are case-sensitive (`contentUrl` ≠
    `contentURL`).
-   Small helper functions make parser code easier to read, test and
    debug.

------------------------------------------------------------------------

## Milestone 4 — Parsed data model

-   Extracted reusable `DatasetDescription` and `VariableDefinition`.
-   Dataset-level properties use a `QMap<QString, QString>`.
-   Integer parsing checks and optional display precision use modern C++
    types; `std::optional<int>` distinguishes an explicit zero from absence.
-   `inspect` reports the parsed metadata, including significantDigits.
-   Source names, target names and displayed ODV labels have distinct purposes.

## Milestone 5 — Streaming converter and ODV header (2027-01-01)

### Current implementation

```bash
./build/odisodv \
  --data-file examples/ocean-data-test-003.txt \
  --output-file examples/ocean-data-test-003-odv.txt \
  convert examples/ocean-data-test-003.json
```

1. Read the source column names at columnNameRow and match each variable
   definition to an exact source name; use `qsizetype` column indices and
   `qint64` line/data-row counters.
2. Construct output-column labels from the bare targetColumn and optional
   compact unit, independently of physical source-column order.
3. For Type, explicit source mapping wins, otherwise use dataset-wide
   stationType, otherwise B. Generate it as a virtual source column with
   index equal to the original source-column count.
4. Sort core metadata in fixed ODV order; append the other metadata and
   data variables in JSON-LD order. Explicit target names must be unique.
5. Collect auxiliary columns in a
   `QMap<QString, QList<OutputColumn>>`, using relatedColumn as key.
   Append QF/STANDARD_DEV to each related main variable in their original
   JSON-LD order; neither auxiliary role has an independent header definition.
   Use `take()` to retrieve and consume the related list, then detect
   unresolved auxiliary relationships.
6. Transfer the quality column's qualityFlagScheme to its main variable
   (ODV default in the absence of a related quality column). Keep the
   actual quality and standard-deviation values unchanged.
7. Emit the global header (Encoding, Version, DataField, DataType),
   MetaVariable and DataVariable definitions in output order, then the
   tab-separated column names. Comment-only separator lines separate sections.
8. Read source records line by line. Check the original column count before
   appending any virtual values. The shared inner loop uses only the prepared
   column indices. Write each row directly to the output stream.
9. Check stream/file status, flush and commit the QSaveFile output; success
   returns exit status 0.

### Header design decisions

-   ODV label and targetColumn are separate; labels contain the compact unit.
-   Core metadata use inferred var_type and value_type; Project Name maps to
    METAPROJECT and other custom metadata to METABASIC. Number → FLOAT and
    Text → INDEXED_TEXT for other variables.
-   Current Station type is TEXT:21 and Type is TEXT:2; broader text length
    and special-character policy remain to be tested.
-   The special ISO timestamp column has no standalone MetaVariable
    definition.
-   Explicit significantDigits wins; fallback is 3 for FLOAT, 0 for text.
    This is display metadata only, not a numerical transformation.
-   Description becomes comment, with whitespace simplified and double
    quotes replaced by single quotes.
-   Map primaryVariableTargetColumn to is_primary_variable T/F.
-   The key_variable attribute remains empty by design. Mapping to the ODV
    semantic key-variable catalogue requires careful parameter/unit/reference
    information; do not infer it from labels alone.

### Performance and robustness decisions

-   Data files may be very large (e.g. 100 GB); never load the complete table
    into memory. Metadata and column mapping are small and prepared once.
-   The row loop is O(number of input/output cells), with memory proportional
    to metadata, column count and the current row rather than record count.
-   Generated values are appended before the inner output-column loop so
    each cell uses the same indexed lookup, with no special ODV Type check.
-   Perform essential structural checks in convert, but defer expensive or
    policy-specific value validation to validate.
-   Use QSaveFile for commit-on-success output. An existing output destination
    can be replaced; an overwrite guard and source/destination path checks
    should be introduced before production use.

### Verified first test

The generated `ocean-data-test-003-odv.txt` was checked and imported into
Ocean Data View on 2027-01-01:

-   13 table columns, 9 observations, consistent row width.
-   Seven MetaVariable and three DataVariable definitions in table order.
-   Generated Type C; cruise 1902798, station 19.
-   Correct geographic position, date/time, project and investigator.
-   Pressure as primary variable; temperature and practical salinity profiles.
-   Temperature QF (ARGO) and standard deviation (0.002) adjacent to temperature.
-   ODV displayed the uncertainty and the profile successfully.
-   Original source values retained in the spreadsheet, including the
    unrounded salinity values.

This verifies the first local end-to-end example; it is not a general
conformance test for all ODIS datasets or all ODV data formats.

### C++/Qt concepts learned

-   range-based for loops, `const auto &` vs `auto` copies and inferred types
-   QString, QStringList, QList, QMap and indexed lookup
-   QMap::value(key, defaultValue), QMap::take() and the ternary operator
-   std::optional::has_value(), value() and value_or()
-   streaming QFile/QTextStream, QSaveFile and error/exit status handling

------------------------------------------------------------------------

# Important Design Decisions

-   Separate loading from parsing.
-   Separate parsing from validation.
-   Separate validation from conversion.
-   Do not introduce classes too early.
-   Introduce classes when they naturally emerge from increasing
    complexity.
-   Prefer explicit, readable code over premature optimization.
-   Follow the JSON-LD hierarchy closely.
-   Keep variable names aligned with schema.org terminology.
-   Introduce helper functions only after repeated patterns emerge.

------------------------------------------------------------------------

# Immediate Next Steps

1.  Commit the verified first conversion milestone along with synchronized
    README, profile, schema descriptions and these development notes.
2.  Implement the `validate` branch incrementally:
    - validate metadata requirements and cross-entry relationships, including
      unique explicit targetColumn, an existing primary data variable, valid
      auxiliary relationships, required qualityFlagScheme and role/dataType.
    - reconcile schema and parser requirements (schemaVersion and dataset
      additionalProperty, optional description, explicit quality scheme).
    - validate actual source records (Type B/C, coordinates, numeric and time
      formats, quality flags, grouping/primary-variable order).
    - distinguish conversion-critical structural errors from policy/scientific
      checks that belong in validation.
3.  Add safe-output path checks and regression tests (reordered source
    columns, missing/explicit station type, absent/multiple auxiliary columns,
    invalid relatedColumn, absent/explicit zero significantDigits).
4.  Implement non-empty fillValue normalization and timestamp assembly
    using the virtual-column mechanism; handle time zones.
5.  Extend simple delimited reading to quoted CSV and large/remote real-world
    datasets, and benchmark throughput and memory.
6.  Keep automatic ODV key-variable matching and the reverse direction
    deferred until the local forward converter is robust.

The next development session should start with a small, well-understood
validation step rather than a large refactor.
