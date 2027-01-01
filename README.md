# ODIS → ODV Generic Spreadsheet Profile

This repository defines an **ODIS-compatible, schema.org-based profile**
for the **automatic generation of ODV Generic Spreadsheets** from
provider-supplied tabular ocean data (CSV / TSV).

The goal is to allow ocean data providers to publish **simple data files
plus structured, web-native metadata**, from which valid ODV Generic
Spreadsheets can be generated **deterministically and reproducibly**.

**Implementation status (2027-01-01):** the C++/Qt reference converter now
generates an ODV Generic Spreadsheet from a local JSON-LD document and
a local delimited data file. The included profile example has been
successfully imported and visualized in Ocean Data View. The converter
is a working proof of concept; full validation and broader input support
are still under development.

------------------------------------------------------------------------

## Motivation

Many ocean data providers publish tabular data (CSV/TSV), but do not
natively produce ODV files.

ODV Generic Spreadsheets require:

-   strict column labels,
-   mandatory geographic metadata (longitude, latitude),
-   specific conventions for variables and metadata.

This project bridges that gap by using:

-   **schema.org / JSON-LD** for dataset discovery (ODIS-compatible),
-   **schema.org-native mapping patterns** to describe column mappings,
-   **JSON Schema** to validate mapping metadata before conversion.

No custom JSON-LD vocabularies or namespaces are required.

ODIS2ODV uses schema.org classes and properties as the carrier model.
ODV-specific conversion instructions are expressed as controlled values
inside schema.org `PropertyValue` objects.

------------------------------------------------------------------------

## Design Principles

-   **Schema.org-based**\
    ODIS2ODV uses schema.org classes and properties wherever possible.
    No custom JSON-LD namespaces are required. ODV-specific conversion
    metadata is expressed as controlled values inside schema.org
    `PropertyValue` objects.
-   **Input-centric mapping**\
    Mappings are defined from *source columns* to *ODV output columns*.
-   **Provider-friendly**\
    Metadata is readable, writable, and understandable by
    non-programmers.
-   **ODIS-compatible**\
    Discovery metadata and conversion metadata coexist in one JSON-LD
    document.
-   **Deterministic conversion**\
    Given the same input and metadata, the same ODV spreadsheet is
    produced.

------------------------------------------------------------------------

## Architecture

ODIS2ODV separates FAIR discovery metadata from deterministic conversion
instructions.

``` text
ODIS / schema.org discovery layer
│
├── Dataset
├── DataDownload
├── variableMeasured
├── description
├── unitText        (optional human-readable unit name)
└── propertyID      (semantic variable identifier, e.g. NERC P01)
        │
        ↓
FAIR discovery


ODIS2ODV conversion profile
inside PropertyValue
│
├── dataField
│     ├── GeneralField
│     ├── Ocean
│     ├── Atmosphere
│     ├── Land
│     ├── IceSheet
│     ├── SeaIce
│     └── Sediment
│
├── dataType
│     ├── GeneralType
│     ├── Profiles
│     ├── TimeSeries
│     └── Trajectories
│
├── stationType (optional dataset-wide default)
│     ├── B
│     └── C
│
├── targetColumn
├── unit
├── unitID
├── significantDigits (optional display precision)
├── primaryVariableTargetColumn
├── columnSeparator
├── columnNameRow
├── dataStartRow
├── fillValue
│
├── role
│     ├── meta
│     ├── data
│     ├── quality
│     ├── standardDeviation
│     └── timeComponent
│
├── relatedColumn
├── qualityFlagScheme
├── dateTimeComponent
└── timeZone
        │
        ↓
deterministic ODV conversion
```

The JSON Schema does not define a new vocabulary. It defines the allowed
controlled values and validation rules of the ODIS2ODV profile.

------------------------------------------------------------------------


## Repository Contents

├── examples\
│ ├── ocean-data-test-003.json\
│ └── ocean-data-test-003.txt\
├── converter/odisodv/\
├── profile\
│ └── odis-profile-odv-generic-spreadsheet.md\
├── schema\
│ └── odv-odis2odv.schema.json\
├── tools\
│ └── jsonValidate.py\
├── jsonValidate.bash\
├── requirements.txt\
├── DEVELOPMENT_NOTES.md\
└── README.md

------------------------------------------------------------------------

### `profile/`

Human-readable profile description (ODIS Book style) defining scope,
semantics, and processing rules.

### `schema/`

JSON Schema for validating schema.org JSON-LD mapping documents.

### `examples/`

Minimal, working JSON-LD examples that:

-   pass schema validation,
-   can drive the reference converter to generate an ODV Generic Spreadsheet.

### `converter/odisodv/`

C++/Qt command-line reference implementation (`odisodv`).

### `DEVELOPMENT_NOTES.md`

Implementation milestones, design decisions, tests, limitations and the
development roadmap.

### `hot/`

JSON-LD files for the Hawaii Ocean Time-Series data hosted at BCO-DMO.

------------------------------------------------------------------------

## Discovering ODV-compatible datasets

ODIS2ODV extends existing schema.org/ODIS JSON-LD metadata with
additional information required for deterministic conversion into an
ODV Generic Spreadsheet.

Datasets following this profile should include the keyword:

```json
"keywords": [
  "ODV-compatible"
]
```

This allows ODIS catalogues and other schema.org-based discovery systems
to identify datasets that can be directly converted and used with
Ocean Data View (ODV).

A typical workflow is:

```text
Search ODIS catalogue
        |
        | keyword: "ODV-compatible"
        v
Find ODV-ready datasets
        |
        v
Download JSON-LD metadata
        |
        v
Run ODIS2ODV converter
        |
        v
Open generated ODV Spreadsheet in ODV
```

The keyword is a discovery hint. The actual conversion instructions are
stored in the JSON-LD metadata using `PropertyValue.additionalProperty`
entries such as `targetColumn`, `role`, and `dataType`.

------------------------------------------------------------------------

## Dataset-level ODV Metadata

ODV collection information is stored using schema.org
`additionalProperty`:

-   `dataField` → ODV domain. Supported values: `GeneralField`, `Ocean`,
    `Atmosphere`, `Land`, `IceSheet`, `SeaIce`, `Sediment`
-   `dataType` → ODV collection type. Supported values: `GeneralType`,
    `Profiles`, `TimeSeries`, `Trajectories`
-   `stationType` → optional dataset-wide default for the ODV `Type` column
    (`B` for bottle measurements, `C` for CTD measurements); if neither a
    mapped source column nor this property is present, use `B`
-   `primaryVariableTargetColumn` → primary ODV variable
-   `columnSeparator` → source table separator
-   `columnNameRow` and `dataStartRow` → 1-based header and first-data row
-   `fillValue` → missing-value representation (profile feature; conversion
    of non-empty markers is not implemented yet)
-   `timeZone` → optional time zone for timestamps (time-zone conversion
    and timestamp assembly are not implemented yet)

------------------------------------------------------------------------

## Core Concept: Column Mapping via `variableMeasured`

Column mappings are expressed using **schema.org-native patterns**:

-   `Dataset.variableMeasured[]`
-   each entry is a `PropertyValue`

### Mapping model

For each source column:

-   `PropertyValue.name`\
    → exact header of the **source column**
-   `additionalProperty(name="targetColumn")`\
    → name of the **ODV output variable**

**Uniqueness:** Each explicitly defined `targetColumn` value MUST be unique
across `Dataset.variableMeasured` within a dataset. This applies to both
metadata and data variables, regardless of their units. Two different source
columns MUST NOT map to the same `targetColumn`. For example, two temperature
measurements can be mapped to `Temperature 1` and `Temperature 2` rather than
both to `Temperature`.

Example:

``` json
{
  "@type": "PropertyValue",
  "name": "Lon",
  "description": "Longitude of the sampling location.",
  "additionalProperty": [
    {
      "@type": "PropertyValue",
      "name": "targetColumn",
      "value": "Longitude"
    }
  ]
}
```

------------------------------------------------------------------------

------------------------------------------------------------------------

## Required and optional ODV core columns

The following ODV target columns are mandatory for ODIS2ODV conversion:

-   `Longitude`
-   `Latitude`

The following ODV target columns are strongly recommended but optional:

-   `Cruise`
-   `Station`
-   `yyyy-mm-ddThh:mm:ss.sss` (a direct mapping is implemented; assembly from
    `dateTimeComponent` columns is planned, see below)

A source-column mapping for `Type` is optional: the output always contains
a `Type` column, either mapped or generated.

For the known ODV metadata columns:

-   `Cruise`
-   `Station`
-   `Longitude`
-   `Latitude`
-   `yyyy-mm-ddThh:mm:ss.sss`
-   `Type`

converters infer the role and datatype. Therefore these properties do
not need to be explicitly provided in the JSON-LD.


For known ODV metadata columns, the JSON-LD only needs the `targetColumn`
mapping. The converter automatically infers `role` and `dataType`.

Custom metadata variables still require explicit `role = meta` and
`dataType`.

If present, `Type` is interpreted as metadata text.

Allowed values in the source data column are:

-   `C` = CTD measurement
-   `B` = bottle measurement

Mapped source values are copied unchanged in the current converter.
Validation of individual data values is planned for the `validate` command.

### Dataset-wide station type

If the source table does not contain a column mapped to `Type`, an optional
`stationType` entry in `Dataset.additionalProperty` can define a constant
station type for the entire dataset.

Example:

``` json
{
  "@type": "PropertyValue",
  "name": "stationType",
  "value": "C"
}
```

Allowed values are `B` (bottle measurement) and `C` (CTD measurement).
The converter generates the ODV `Type` metadata column using this value
for every observation. No corresponding entry in `variableMeasured` is
required.

If a source column is explicitly mapped to `Type` via `variableMeasured`,
its values take precedence over the dataset-wide default. This allows
station types to vary between profiles within the same dataset.

| Source column mapped to `Type` | `stationType` | ODV output |
| --- | --- | --- |
| Yes | Specified or omitted | Use source column values |
| No | `B` or `C` | Generate a constant `Type` column |
| No | Omitted | Generate a constant `Type` column with `B` |

The dataset-wide fallback is used only when there is no explicit mapping
to `Type`, not when a mapped cell happens to be empty or invalid.

## Enriching an existing ODIS JSON-LD for ODV compatibility

Many data providers already publish an ODIS-compatible
`schema.org/Dataset` JSON-LD document. ODIS2ODV does **not** replace
this metadata.

Instead, the existing JSON-LD document is enriched with additional
schema.org information that allows deterministic conversion into an ODV
Generic Spreadsheet.

### 1. Keep the existing Dataset metadata

Existing discovery metadata remains unchanged, for example:

-   `name`
-   `description`
-   `identifier`
-   `license`
-   `spatialCoverage`
-   `temporalCoverage`
-   `distribution`

The data file should be referenced through:

``` json
{
  "@type": "DataDownload",
  "contentUrl": "https://example.org/data.csv",
  "encodingFormat": "text/csv"
}
```

### 2. Add ODV dataset-level information

ODV-specific collection information is added through
`Dataset.additionalProperty`:

``` json
{
  "@type": "PropertyValue",
  "name": "dataField",
  "value": "Ocean"
}
```

Common ODIS2ODV properties are:

-   `dataField` with supported values: `GeneralField`, `Ocean`,
    `Atmosphere`, `Land`, `IceSheet`, `SeaIce`, `Sediment`
-   `dataType` with supported values: `GeneralType`, `Profiles`,
    `TimeSeries`, `Trajectories`
-   `stationType` (optional dataset-wide default: `B` or `C`; fallback `B`)
-   `primaryVariableTargetColumn`
-   `columnSeparator`
-   `columnNameRow`
-   `dataStartRow`
-   `fillValue`
-   `timeZone` (optional IANA time-zone identifier)

The converter reads source column names from `columnNameRow` and starts importing observations at `dataStartRow`. Rows between these positions are skipped. Unit rows are not parsed because unit information is provided by `unitText`, `unit`, and `unitID`.

### 3. Add mappings for measured variables

Each source column is described using `Dataset.variableMeasured`.

Example:

``` json
{
  "@type": "PropertyValue",
  "name": "Temperature",
  "description": "Sea water temperature",
  "unitText": "degrees Celsius",
  "propertyID": "https://vocab.nerc.ac.uk/collection/P01/current/TEMPPR01/",
  "additionalProperty": [
    {
      "@type": "PropertyValue",
      "name": "targetColumn",
      "value": "Temperature"
    },
    {
      "@type": "PropertyValue",
      "name": "unit",
      "value": "degC"
    },
    {
      "@type": "PropertyValue",
      "name": "unitID",
      "value": "https://vocab.nerc.ac.uk/collection/P06/current/UPAA/"
    },
    {
      "@type": "PropertyValue",
      "name": "dataType",
      "value": "Number"
    },
    {
      "@type": "PropertyValue",
      "name": "role",
      "value": "data"
    },
    {
      "@type": "PropertyValue",
      "name": "significantDigits",
      "value": 3
    }
  ]
}
```

Rules:

-   `name` is always the exact source column name
-   `targetColumn` defines the ODV output variable name without a unit suffix
    (for example `Temperature`)
-   `unit` defines the normalized ODV unit label (for example `degC`); the
    converter constructs the label as `targetColumn [unit]` when a unit is
    provided. It does not perform numerical unit conversion
-   `dataType` is `Number` or `Text` for ordinary variables; known core ODV
    metadata types are inferred
-   `role` is `meta` or `data` for ordinary variables
-   `unitID` SHOULD provide a persistent machine-readable unit identifier
    (for example a NERC P06 URI)
-   `significantDigits` optionally defines ODV display precision for a numeric variable
-   `description` contains human-readable explanations
-   `unitText` is optional and contains the human-readable unit name (for example `degrees Celsius` or `Number per millilitre`). It is not used for ODV column generation.
-   `propertyID` SHOULD contain persistent semantic identifiers (for
    example NERC vocabulary URIs)

#### Display precision (`significantDigits`)

The optional per-column property `significantDigits` is stored in
`Dataset.variableMeasured[].additionalProperty`:

```json
{
  "@type": "PropertyValue",
  "name": "significantDigits",
  "value": 3
}
```

The value is a non-negative integer (0 to 2147483647, matching the
32-bit signed integer range used by the Qt/C++ converter). In ODV this
property specifies the number of digits **after the decimal point**,
not the total number of significant figures. For example, `3` displays
`13.873`, `2` displays `13.87`, and `1` displays `13.9`.

The converter maps this property to the ODV variable-definition attribute
`significant_digits`. It is display metadata only: the original numeric
values in the source table are not rounded or truncated during conversion.
When omitted, the reference converter writes `3` for `FLOAT` variables
and `0` for text variables. An explicitly supplied value takes precedence.
A value of `0` is valid and means zero decimal places; it is not equivalent
to omitting the property.

### 4. Describe auxiliary variables

Some columns do not become independent ODV variables but provide
additional information for another column. Timestamp component columns
are handled separately using `role = timeComponent`.

Auxiliary columns reference an existing, unique `targetColumn` through
`relatedColumn`. Multiple auxiliary columns, such as a quality flag and a
standard deviation, may reference the same target without violating the
`targetColumn` uniqueness rule.

The output labels are `QF` for `role = quality` and `STANDARD_DEV` for
`role = standardDeviation`. A variable's auxiliary columns immediately
follow it in the spreadsheet, in their relative order in `variableMeasured`.
Both orders (QF then standard deviation, or standard deviation then QF)
are supported by the mapping. Auxiliary columns are emitted only when
explicitly mapped; no extra QF or standard-deviation columns are synthesized.
Their labels may repeat for different main variables.

A quality column's `qualityFlagScheme` is written as `qf_schema` in the
**related main variable's** header definition (default `ODV` if no related
quality column is mapped). Standard-deviation values use the unit of their
related variable. Neither auxiliary role gets a standalone variable
definition in the ODV header.

#### Quality flags

``` json
{
  "@type": "PropertyValue",
  "name": "Temperature_QF",
  "description": "Quality flag for the temperature observation.",
  "additionalProperty": [
    {
      "@type": "PropertyValue",
      "name": "role",
      "value": "quality"
    },
    {
      "@type": "PropertyValue",
      "name": "qualityFlagScheme",
      "value": "WOCEBOTTLE"
    },
    {
      "@type": "PropertyValue",
      "name": "relatedColumn",
      "value": "Temperature"
    }
  ]
}
```

#### Standard deviations

``` json
{
  "@type": "PropertyValue",
  "name": "Temperature_sd",
  "description": "Standard deviation of the temperature observation.",
  "additionalProperty": [
    {
      "@type": "PropertyValue",
      "name": "role",
      "value": "standardDeviation"
    },
    {
      "@type": "PropertyValue",
      "name": "relatedColumn",
      "value": "Temperature"
    }
  ]
}
```

### 5. Validate the enriched JSON-LD

The enriched document should validate against the ODIS2ODV JSON Schema
before conversion.

The converter only uses the information contained in the JSON-LD and
does not rely on provider-specific APIs or conventions.

------------------------------------------------------------------------

------------------------------------------------------------------------

## Timestamp assembly from separate columns (profile feature; planned)

The reference converter currently supports an already existing source timestamp
mapped directly to `yyyy-mm-ddThh:mm:ss.sss`. The following component-based
mapping is defined by the profile and schema but has not yet been implemented
in the C++ converter.

A provider does not need to supply a single ISO 8601 timestamp column.

If the source table contains separate columns such as `Year`, `Month`,
`Day`, `Hour`, `Minute`, or `Second`, ODIS2ODV can describe how the
converter should assemble the optional ODV timestamp column:

`yyyy-mm-ddThh:mm:ss.sss`

Example:

``` json
{
  "@type": "PropertyValue",
  "name": "Year",
  "description": "Year component of the observation date.",
  "additionalProperty": [
    {
      "@type": "PropertyValue",
      "name": "role",
      "value": "timeComponent"
    },
    {
      "@type": "PropertyValue",
      "name": "dateTimeComponent",
      "value": "year"
    }
  ]
}
```

Allowed `dateTimeComponent` values are:

-   `year`
-   `month`
-   `day`
-   `hour`
-   `minute`
-   `second`
-   `millisecond`
-   `date`
-   `time`

For combined date or time components, the following formats are
supported:

-   `date`
    -   `yyyy-mm-dd`
    -   `yyyy-mm`
-   `time`
    -   `hh:mm:ss.sss`
    -   `hh:mm:ss`
    -   `hh:mm`

If needed, `Dataset.additionalProperty` may define a `timeZone`, for
example `UTC`.

------------------------------------------------------------------------

## Metadata validation vs data validation

The JSON Schema validates the JSON-LD mapping metadata.

It can validate values that are present in the JSON-LD document, for
example `dataField`, `dataType`, `stationType`, `role`,
`qualityFlagScheme`, `dateTimeComponent`, `significantDigits`, and `targetColumn`.

It cannot validate values that occur only in the source data table, for
example:

-   `Type` column values (`C` or `B`)
-   longitude and latitude numeric ranges
-   timestamp component formats
-   quality flag values

These checks belong to converter-level data validation. The `validate`
command is not implemented yet. The current `convert` command performs basic
structural checks (header/data row positions, mapped source columns, row
width, auxiliary relationships, and file access), but is not a full metadata
or scientific data validator.

## Validation Workflow

Before conversion, metadata files SHOULD be validated:

1.  **JSON syntax**
2.  **JSON Schema Draft 2020-12 validation**
3.  *(Optional)* JSON-LD expansion sanity check

Create a Python environment:

``` bash
python3 -m venv .venv
source .venv/bin/activate

pip install -r requirements.txt
```

Validate the example metadata:

``` bash
./jsonValidate.bash
```

or directly:

``` bash
python3 tools/jsonValidate.py \
  schema/odv-odis2odv.schema.json \
  examples/ocean-data-test-003.json
```

A successful validation prints:

``` text
Valid!
```

The schema validates the ODIS2ODV mapping description before conversion
into an ODV Generic Spreadsheet.

Uniqueness of `targetColumn` values across different entries in
`variableMeasured`, resolution of `relatedColumn`, and the existence of
the primary variable as a mapped data column are cross-entry constraints.
These must also be checked by converter-level metadata validation; the JSON
Schema alone does not establish them all. A successful schema validation is
not a guarantee that every supported profile feature is implemented in the
reference converter.

### Note on units

ODIS2ODV uses `targetColumn` as the authoritative ODV output definition.

Example:

``` json
{
  "name": "targetColumn",
  "value": "Temperature"
}
```

ODIS2ODV distinguishes three unit-related fields:

- `unit` is the normalized unit label used for ODV output, for example `degC`.
- `unitID` is a persistent machine-readable identifier for that unit, preferably
  a resolvable vocabulary URI such as a NERC P06 URI.
- schema.org `unitText` is the optional human-readable unit name.

`unitText` provides the human-readable unit name, `unit` provides the compact ODV unit label, and `unitID` provides the persistent machine-readable identifier. `targetColumn` defines the ODV variable name.


## ODIS2ODV Converter

The repository contains a reference implementation of the ODIS2ODV
converter written in C++ using the Qt framework.

The converter is implemented as the command-line application
`odisodv` and is located in:

```text
converter/odisodv/
```

The command-line interface provides three commands:

```text
odisodv inspect <source>
odisodv --data-file <data-file> --output-file <output-file> convert <source>
odisodv validate <source>      # reserved; not implemented yet
```

### Convert the example

After building the executable, run from the repository root:

```bash
./build/odisodv \
  --data-file examples/ocean-data-test-003.txt \
  --output-file examples/ocean-data-test-003-odv.txt \
  convert examples/ocean-data-test-003.json
```

Use a distinct output path. The current writer (`QSaveFile`) can replace
an existing destination file on successful commit; an overwrite guard is
planned.

### Output structure and mapping

The reference implementation resolves source-column indices and builds its
output-column list once from the source header. The spreadsheet contains:

1. Dataset header: UTF-8 encoding, ODV Spreadsheet V4.8, `DataField` and
   `DataType`.
2. `MetaVariable` definitions for metadata (excluding the special timestamp).
3. `DataVariable` definitions for measured variables.
4. Tab-separated column names and data rows.

The definitions follow the actual order of their corresponding table columns:

1. Core metadata in the order `Cruise`, `Station`, `Type`,
   `yyyy-mm-ddThh:mm:ss.sss`, `Longitude`, `Latitude` (where applicable).
2. Other metadata, in JSON-LD order.
3. Data variables, in JSON-LD order.

Each main variable's explicitly mapped auxiliary columns follow it immediately.
Unmapped source columns are not copied.

| ODV attribute | Source or reference-converter rule |
| --- | --- |
| `label` | `targetColumn`, with ` [unit]` appended if specified |
| `var_type` | Inferred for metadata; see the profile's ODV header mapping table |
| `value_type` | `Number` → `FLOAT`; `Text` → `INDEXED_TEXT`; core metadata have specific inferred types |
| `significant_digits` | Explicit `significantDigits`, otherwise 3 for FLOAT and 0 for text |
| `qf_schema` | Related quality column's `qualityFlagScheme`, otherwise ODV |
| `comment` | Column `description`, with whitespace simplified and double quotes replaced by single quotes |
| `is_primary_variable` | T for the data variable matching `primaryVariableTargetColumn`, F otherwise |
| `key_variable` | Empty; ODV key-variable associations are not implemented |

The converter performs a streaming, row-by-row conversion. Generated
columns such as the fallback `Type` are represented by virtual source-column
indices and appended to the current row before the generic output-column
loop. No entire data table is stored in memory, and no per-value column-name
searches are needed. Output is written using `QSaveFile` and committed upon
successful completion.

### Verified milestone (2027-01-01)

The conversion of `ocean-data-test-003` and subsequent import into ODV were
successful. The generated test spreadsheet has 13 columns and 9 observations,
7 metadata definitions and 3 data-variable definitions, generated station
type C, pressure as primary variable, an ARGO quality flag and a temperature
standard deviation. ODV displays the original profile, station metadata,
quality information and uncertainty.

### Current scope and known limitations

The working converter supports local JSON-LD and simple delimiter-separated
source tables (including TSV); it does not yet download from `contentUrl`
or follow remote JSON-LD URLs. Source records are split by the configured
delimiter; quoted CSV fields, embedded delimiters and multiline records
are not fully supported. Directly mapped timestamps work; component assembly
and time-zone normalization are planned. Non-empty missing-value marker
normalization is not yet implemented. Full metadata/data validation,
general handling of special characters in header labels and arbitrary text
lengths, automatic key-variable associations, unit conversions, and reverse
ODV → JSON-LD conversion remain future work. See `DEVELOPMENT_NOTES.md`
for the roadmap.

### Build requirements

Building the converter requires:

* a C++17-compatible compiler,
* CMake 3.14 or newer,
* Qt 5 or Qt 6 with the Core module.

On Debian or Ubuntu, the required development packages can, for
example, be installed for Qt 6 with:

```bash
sudo apt install build-essential cmake qt6-base-dev
```

Alternatively, for Qt 5:

```bash
sudo apt install build-essential cmake qtbase5-dev
```

### Building from the command line

Clone the repository and configure an out-of-source build:

```bash
git clone https://github.com/smieruch/odis2odv.git
cd odis2odv

cmake -S converter/odisodv -B build
cmake --build build
```

The resulting executable is located in the build directory:

```bash
./build/odisodv --help
```

For example, the included JSON-LD test dataset can be inspected with:

```bash
./build/odisodv inspect examples/ocean-data-test-003.json
```

### Editor integration with `clangd` (`compile_commands.json`)

For a better C++ development experience with language servers such as
`clangd` (for example with Emacs/Eglot), it is recommended to generate a
`compile_commands.json` file during the CMake configuration.

Create the build directory with:

```bash
cmake -S converter/odisodv -B build \
      -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
``

The generated file contains the exact compiler commands used for every
source file, including C++ standard settings, include paths, and compiler
definitions. This allows clangd to correctly understand the project,
including Qt headers.

For convenience, create a symbolic link in the repository root:

```bash
ln -s build/compile_commands.json compile_commands.json
```

The symbolic link allows editors and development tools to automatically
discover the compilation database.


The build directory contains generated files and should not be committed
to the repository.

### Building with Qt Creator

The converter can also be built using Qt Creator:

1. Open `converter/odisodv/CMakeLists.txt`.
2. Select a Qt 5 or Qt 6 desktop kit.
3. Configure and build the project.
4. Run the resulting `odisodv` executable with the desired command-line
   arguments.


------------------------------------------------------------------------

## License

Documentation, specifications, schemas, and examples in this repository
are licensed under the **Creative Commons Attribution 4.0 International
License (CC BY 4.0)**.

Software code is licensed under the **MIT License**, unless
stated otherwise.
