<!--
Licensed under CC BY 4.0
https://creativecommons.org/licenses/by/4.0/
-->

# ODIS Profile: ODV Generic Spreadsheet Mapping

**Profile ID:** odis-profile-odv-generic-spreadsheet  
**Status:** Stable  
**Version:** 1.0

---

## Overview

This profile defines a web-first pattern for publishing ocean datasets so they
can be automatically converted into ODV Generic Spreadsheets.

It uses:

- schema.org for dataset discovery and access
- schema.org-native structures (`Dataset`, `DataDownload`, `PropertyValue`,
  `variableMeasured`, `additionalProperty`, `description`, `unitText`,
  `propertyID`)
- ODIS2ODV profile-specific controlled values inside schema.org
  `PropertyValue.name`, for example `targetColumn`, `role`,
  `qualityFlagScheme`, and `relatedColumn`

The profile targets data providers publishing CSV/TSV style tabular datasets and services that
generate ODV-compatible outputs programmatically.

**Reference implementation status (2027-01-01):** Local JSON-LD plus local
delimited-table conversion, ODV header generation, station-type fallback,
auxiliary-column attachment and an ODV test import are implemented. The profile
also specifies features not yet implemented, notably timestamp assembly,
time-zone conversion, missing-value normalization and full data validation.
The normative mapping model is not limited to those features currently
implemented by the reference converter.

---

## Design Goals

The profile is designed to be:

- deterministic
- FAIR
- machine-readable
- AI-ready
- schema.org-native
- minimal

Every semantic concept is represented exactly once. The profile intentionally avoids duplicate
metadata, custom vocabularies, and inferred mappings wherever possible.

---

## Scope

### In scope

- Dataset landing pages with embedded JSON-LD
- Tabular provider data (CSV, TSV)
- Deterministic generation of ODV Generic Spreadsheets
- ODV collection metadata description
- Source-column to ODV-column mappings
- Auxiliary column descriptions for quality flags and standard deviations

### Out of scope

- Scientific quality control
- Defining new quality flag semantics
- ODV binary collections
- NetCDF generation

---

## ODIS2ODV Dataset

An ODIS2ODV document is represented as a schema.org `Dataset`. The dataset contains the general dataset metadata together with the information required to map the source data to an ODV Generic Spreadsheet.

### schemaVersion

**Required**

The `schemaVersion` property MUST be present and identifies the version of the ODIS2ODV profile used to create the JSON-LD document. It allows software, including the ODIS2ODV converter, to determine which version of the profile the document conforms to.

The value SHOULD follow semantic versioning (e.g. `1.0.0`).

A simple version string is sufficient. A resolvable URL identifying the profile version MAY be used in future profile releases.

**Example**

```json
"schemaVersion": "1.0.0"
```

---

## Alignment with ODIS Patterns

This profile follows ODIS conventions:

- `schema.org/Dataset` for discovery
- `distribution.contentUrl` for machine-accessible source files
- `variableMeasured` for variable descriptions
- `PropertyValue` for measured-variable metadata
- `additionalProperty` as the schema.org extension mechanism for additional
  characteristics where no more specific schema.org property exists

ODIS harvesters can index datasets without understanding the ODV conversion
metadata.

---

## Vocabulary and Profile Terms

The JSON-LD document uses schema.org terms and does not introduce a custom
JSON-LD namespace.

However, some ODIS2ODV concepts are expressed as controlled string values inside
schema.org `PropertyValue.name`. These values are part of this profile, not
native schema.org vocabulary terms.

Examples:

- `targetColumn`
- `unit`
- `unitID`
- `significantDigits`
- `role`
- `qualityFlagScheme`
- `relatedColumn`
- `dataField`
- `dataType`
- `stationType`
- `primaryVariableTargetColumn`
- `columnSeparator`
- `columnNameRow`
- `dataStartRow`
- `fillValue`
- `timeZone`
- `dateTimeComponent`

This means ODIS2ODV is best described as **schema.org-based** and
**schema.org-compatible**, using schema.org extension points rather than a custom
ontology.

---

## Dataset discovery

ODIS2ODV-compatible datasets SHOULD include:

```json
"keywords": [
  "ODV-compatible"
]
```

Datasets following this profile SHOULD include the keyword
ODV-compatible in Dataset.keywords to support discovery of ODV-ready
datasets in ODIS catalogues.


## Required Dataset Metadata

A conforming dataset MUST provide:

- `@context`
- `@type: Dataset`
- `@id`
- `identifier`
- `name`
- `schemaVersion`
- `distribution`
- `distribution.contentUrl`
- `variableMeasured`
- `additionalProperty` with the required dataset-wide mapping properties

A dataset-level `description` is strongly recommended for ODIS discovery.

The following ODV core target-column mappings are mandatory for successful ODV conversion:

- `Longitude`
- `Latitude`

The following ODV metadata columns are strongly recommended but not mandatory:

- `Cruise`
- `Station`
- `yyyy-mm-ddThh:mm:ss.sss`

The ODV time column is not mandatory,
because ODV can handle datasets without timestamps.

An explicit source mapping to `Type` is optional. The converter SHALL emit
a `Type` metadata column from the mapped source column, from the optional
dataset-level `stationType` property, or from the fallback value `B` (see below).

`Type` is interpreted as metadata text.

Allowed source data values are:

- `C` = CTD measurement
- `B` = bottle measurement

Converter-level data validation SHOULD check that no other values occur.
The reference convert command currently copies mapped values unchanged; the
full validate command is planned.

---

## Dataset-Level ODV Metadata and Conversion Hints

Dataset-level information is encoded as:

`Dataset.additionalProperty[]`

Each entry is a schema.org `PropertyValue`.

### ODV Collection Metadata

#### dataField

Defines the ODV scientific domain.

Supported ODV values:

- `GeneralField`
- `Ocean`
- `Atmosphere`
- `Land`
- `IceSheet`
- `SeaIce`
- `Sediment`

Example:

```json
{
  "@type": "PropertyValue",
  "name": "dataField",
  "value": "Ocean"
}
```

#### dataType

Defines the ODV data organization.

Supported ODV values:

- `GeneralType`
- `Profiles`
- `TimeSeries`
- `Trajectories`

Example:

```json
{
  "@type": "PropertyValue",
  "name": "dataType",
  "value": "Profiles"
}
```

#### stationType

**Optional**

Defines a dataset-wide default for the ODV `Type` metadata column.

Allowed string values are:

- `B` = bottle measurement
- `C` = CTD measurement

Example:

```json
{
  "@type": "PropertyValue",
  "name": "stationType",
  "value": "C"
}
```

If no source column is mapped to `Type`, the converter SHALL generate a
`Type` column containing the specified `stationType` value for every
observation. No corresponding entry in `variableMeasured` is required.

If a source column is explicitly mapped to `Type` via `variableMeasured`,
its values SHALL take precedence over `stationType`. This allows station
types to vary between profiles within a dataset. The dataset-wide default
is not used to replace missing or invalid values in a mapped source column.

If neither a source column mapped to `Type` nor `stationType` is provided,
the converter SHALL generate a constant `Type` column with value `B`.

| Source column mapped to `Type` | `stationType` | ODV output |
| --- | --- | --- |
| Yes | Specified or omitted | Use source column values |
| No | `B` or `C` | Generate a constant `Type` column |
| No | Omitted | Generate a constant `Type` column with `B` |

---

## Conversion Hints

### primaryVariableTargetColumn

Defines the ODV primary variable. It MUST reference an existing, unique
`targetColumn` with `role = data`, without a unit suffix. The corresponding
`DataVariable` definition has `is_primary_variable="T"`; other data variables
have `is_primary_variable="F"`. This designation does not reorder the data columns.

For profile datasets this is typically the vertical coordinate, for example
pressure or depth.

Example:

```json
{
  "@type": "PropertyValue",
  "name": "primaryVariableTargetColumn",
  "value": "Pressure"
}
```

### columnSeparator

Defines the source file separator.

Examples:

- tab (`\t`)
- comma
- semicolon

### columnNameRow

**Required**

Defines the 1-based row number containing the source column names.

The converter reads this row using `columnSeparator` and matches its values
against `PropertyValue.name` in `Dataset.variableMeasured`.

Example:

```json
{
  "@type": "PropertyValue",
  "name": "columnNameRow",
  "value": 5
}
```

### dataStartRow

**Required**

Defines the 1-based row number of the first source-data record.

Rows between `columnNameRow` and `dataStartRow` are skipped. Unit rows or other
provider-specific header rows are not parsed by the converter because unit
information is encoded in `unitText`, `unit`, and `unitID`.

`dataStartRow` MUST be greater than `columnNameRow`.

The JSON Schema validates that both row properties are positive integers. The
relationship `dataStartRow > columnNameRow` MUST additionally be checked by the
converter because the values occur in separate `PropertyValue` array entries.

Example:

```json
{
  "@type": "PropertyValue",
  "name": "dataStartRow",
  "value": 7
}
```

### fillValue

Defines the missing-value marker.

`fillValue` is optional.

The following dataset-level entries are required:

- `dataField`
- `dataType`
- `primaryVariableTargetColumn`
- `columnSeparator`
- `columnNameRow`
- `dataStartRow`

The following dataset-level entries are optional:

- `stationType`
- `fillValue`
- `timeZone`

`timeZone` specifies the time zone of source timestamps when the source data does not already
contain an explicit UTC offset. The value **SHALL** be a standard **IANA time-zone identifier**, for
example `UTC`, `Pacific/Honolulu`, or `Europe/Berlin`.

When `timeZone` is present, the converter **SHALL** interpret all source timestamps in the specified time
zone and convert them to UTC before generating the ODV timestamp column (`yyyy-mm-ddThh:mm:ss.sss`).

If `timeZone` is omitted, the converter **SHALL** preserve the source timestamps without timezone
conversion. In this case, the timezone of the timestamps is considered unknown.

**Implementation note:** the current reference converter copies mapped timestamps
and data values as supplied. Time-zone normalization and conversion of non-empty
`fillValue` markers are profile features still to be implemented.

---

## Column Mapping Model

Column mappings are represented through:

`Dataset.variableMeasured[]`

Each item is a schema.org `PropertyValue` and represents one source column.

Required:

- `PropertyValue.name`

`PropertyValue.name` MUST contain the exact column header as it appears in the source data table. In
this profile, `name` therefore serves as the explicit source-column identifier. A separate
`sourceColumn` property is not required.

The source-column name is intentionally kept in the native schema.org `name` property to avoid
duplicating the same information in an additional profile-specific `PropertyValue`.


For regular data and metadata columns, the ODV output variable is defined by:

`additionalProperty(name="targetColumn")`

Example:

```json
{
  "@type": "PropertyValue",
  "name": "Lon",
  "description": "Longitude of the sampling location.",
  "unitText": "degrees east",
  "propertyID": "https://vocab.nerc.ac.uk/collection/P01/current/ALONZZ01/",
  "additionalProperty": [
    {
      "@type": "PropertyValue",
      "name": "targetColumn",
      "value": "Longitude"
    }
  ]
}
```

---

## Native schema.org Column Metadata

Columns SHOULD use native schema.org properties where available.

### name

Use `PropertyValue.name` for the exact source-column header.

Within `Dataset.variableMeasured`, `name` is not merely a descriptive variable label. It is the machine-actionable identifier used to locate the corresponding column in the source table. Human-readable scientific meaning SHOULD be provided through `description`, while persistent semantic meaning SHOULD be provided through `propertyID`.

### description

Use `PropertyValue.description` for human-readable variable definitions,
comments, explanations, or method notes. The reference converter uses this
property as the ODV variable-definition `comment`, simplifying whitespace
and replacing double quotes with single quotes to preserve the attribute
syntax. Auxiliary columns and the special timestamp do not get standalone
variable definitions.

### unitText

Use `PropertyValue.unitText` for the concise, human-readable name of the
physical unit, for example `degrees Celsius`, `decibar`, or
`Number per millilitre`.

`unitText` is optional. If the source column has no physical unit, `unitText`
SHOULD be omitted rather than set to an empty string. If present, `unitText`
SHALL contain the unit name itself, not a sentence describing unit provenance,
conversion, or display conventions. Such explanatory information belongs in
`description`.

`unitText` is informational schema.org metadata. The ODV converter MUST NOT
derive ODV output column names or ODV unit labels from `unitText`.

The three unit-related fields have distinct purposes:

- `unitText`: human-readable unit name
- `unit`: compact unit label used in the generated ODV Generic Spreadsheet
- `unitID`: persistent machine-readable unit identifier, preferably a NERC P06 URI

For columns without a physical unit, all three fields SHOULD be omitted. For
quantitative columns with a physical unit, all three SHOULD normally be
provided when the information is available. Legacy or incomplete source
metadata may provide only a subset.

Example:

- `targetColumn`: `Temperature`
- `unitText`: `degrees Celsius`
- `unit`: `degC`
- `unitID`: `https://vocab.nerc.ac.uk/collection/P06/current/UPAA/`

If the source notation differs from the normalized ODV label, the distinction
SHOULD be explained in `description`, for example: `The original source unit is
degrees Celsius; the ODV target uses the compact unit label degC.`

### propertyID

Use `PropertyValue.propertyID` for persistent semantic identifiers such as NERC
P01 URIs.

Example:

```json
"propertyID": "https://vocab.nerc.ac.uk/collection/P01/current/TEMPPR01/"
```

Free-text names SHOULD NOT be placed in `propertyID`; use `description` instead.

---

## ODIS2ODV Per-Column Metadata

Per-column conversion metadata is expressed through
`PropertyValue.additionalProperty[]`.

### dataType

Allowed values for ordinary variables (as defined by the JSON Schema):

- `Text`
- `Number`

The reference converter maps these values to `INDEXED_TEXT` and `FLOAT`,
respectively. The special ODV timestamp is identified by its target-column
name or by time-component mappings; it does not require an explicit
per-column `dataType`. An independent DateTime-valued variable type is not
currently supported by the schema or converter.

### role

Allowed values:

- `meta`
- `data`
- `quality`
- `standardDeviation`
- `timeComponent`

Regular ODV columns use:

- `role = meta`
- `role = data`

Auxiliary columns use:

- `role = quality`
- `role = standardDeviation`

### targetColumn

Required for regular ODV data and metadata columns.

It defines the ODV output variable name without a unit suffix. Units are described
separately with `unit` and `unitID`.

Each explicitly defined `targetColumn` MUST be unique across
`Dataset.variableMeasured` within the dataset, regardless of role or unit.
Two independent measurements of temperature, for example, require different
target names. This is a cross-entry constraint for converter-level metadata
validation; the JSON Schema alone does not enforce general uniqueness of
nested target names.

Auxiliary columns are not independent ODV variables and use `relatedColumn`
instead. Multiple auxiliary columns may reference the same target.

### unit

Defines the compact unit label used in the generated ODV Generic Spreadsheet,
for example `degC`, `dbar`, `degrees_east`, or `1/ml`.

The value may differ from the human-readable `unitText` label. For example,
`unitText = Number per millilitre` may be paired with `unit = 1/ml`.

`unit` SHOULD normally be provided for quantitative variables with a physical
unit. If no physical unit applies, `unit` SHOULD be omitted rather than set to
an empty string. For genuinely dimensionless quantitative variables, a suitable
label such as `1` MAY be used. It is normally omitted for textual metadata,
timestamps, and quality flags.

### unitID

Provides a persistent machine-readable identifier for the unit. A resolvable
vocabulary URI SHOULD be used, preferably a NERC P06 URI where available.

`unitID` SHOULD normally accompany `unit` for quantitative variables when a
suitable persistent identifier is available. It improves semantic
interoperability and AI-readiness, but it does not replace either the
human-readable `unitText` value or the compact ODV `unit` value. If no physical
unit applies, `unitID` SHOULD be omitted.


Example for abundance data:

```json
{
  "@type": "PropertyValue",
  "name": "ProchlBact",
  "description": "Prochlorococcus abundance. The original source notation is #/ml; the ODV target uses the compact unit label 1/ml.",
  "unitText": "Number per millilitre",
  "propertyID": "https://vocab.nerc.ac.uk/collection/P01/current/...",
  "additionalProperty": [
    {
      "@type": "PropertyValue",
      "name": "targetColumn",
      "value": "ProchlBact"
    },
    {
      "@type": "PropertyValue",
      "name": "unit",
      "value": "1/ml"
    },
    {
      "@type": "PropertyValue",
      "name": "unitID",
      "value": "https://vocab.nerc.ac.uk/collection/P06/current/UCML/"
    }
  ]
}
```

The following target columns are mandatory:

- `Longitude`
- `Latitude`

The following target columns are strongly recommended but optional:

- `Cruise`
- `Station`
- `yyyy-mm-ddThh:mm:ss.sss`

A source mapping for `Type` is optional. The output Type column is generated
from the dataset-wide `stationType` or the default `B` if no mapping is supplied.

A mapped `Type` column takes precedence over the optional dataset-level
`stationType` property.

For `targetColumn = Type`, allowed source data values are:

- `C` = CTD measurement
- `B` = bottle measurement

Converter-level data validation SHOULD check these values; the reference
convert command currently copies them without per-value validation.

For known ODV metadata target columns such as `Cruise`, `Station`,
`Longitude`, `Latitude`,
`yyyy-mm-ddThh:mm:ss.sss`, and `Type`, converters may infer `role = meta`
and the appropriate datatype. Therefore `role` and `dataType` do not need to
be repeated for these known ODV columns.

### significantDigits

**Optional**

Defines the display precision of a numeric ODV variable. It is encoded as a
`PropertyValue` in `Dataset.variableMeasured[].additionalProperty`.

The value MUST be a non-negative integer (0 to 2147483647, matching the
32-bit signed integer range used by the Qt/C++ converter).

Example:

```json
{
  "@type": "PropertyValue",
  "name": "significantDigits",
  "value": 3
}
```

Despite the name, this ODV-specific property specifies the number of digits
after the decimal point, rather than the total number of significant figures.
For example, the numeric value `13.873` is displayed as `13.873` with a value
of `3`, as `13.87` with `2`, or as `13.9` with `1`. A value of `0` specifies
zero decimal places and is distinct from an omitted property.

When specified, the converter SHALL map this value to the `significant_digits`
attribute of the corresponding ODV variable definition. This property controls
display precision only. The converter MUST NOT round or truncate the source
numeric values based on `significantDigits`.

When omitted, the reference converter uses a deterministic default of
3 for `FLOAT` and 0 for text variables. Explicit values take precedence.

### relatedColumn

Required for auxiliary columns with `role = quality` or `role = standardDeviation`.

`relatedColumn` contains the final ODV target variable name of the measured
variable to which the auxiliary column belongs.

It MUST refer to the `targetColumn` value, not to the original source column name or to a unit-qualified label.

The corresponding auxiliary column SHALL immediately follow its main
variable in the output (together with any other auxiliary columns for
that variable). `role = quality` generates the column label `QF`;
`role = standardDeviation` generates `STANDARD_DEV`. When both are
mapped, either relative order is allowed; the reference converter preserves
their relative JSON-LD order. No auxiliary column is generated if it is
not mapped. Repeated auxiliary labels for different target variables
are permitted.

Example:

```json
{
  "@type": "PropertyValue",
  "name": "Temperature_sd",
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

### qualityFlagScheme

Required for quality flag columns.

It contains an ODV-supported quality flag set name, for example:

- `ARGO`
- `WOCEBOTTLE`
- `SEADATANET`
- `QARTOD`
- `PANGAEA`

The scheme is written as `qf_schema` in the header definition of the main
variable referenced by `relatedColumn`, not in a separate QF definition.
The reference converter writes the default `ODV` scheme for main variables
with no mapped quality column. This default does not create a QF column.

---



For known ODV core metadata columns:

- `Cruise`
- `Station`
- `Longitude`
- `Latitude`
- `yyyy-mm-ddThh:mm:ss.sss`
- `Type`

the converter infers:

- `role`
- `dataType`

Therefore these properties do not need to be provided in the JSON-LD mapping.

## Timestamp Assembly from Separate Columns

**Profile feature; planned in the reference implementation.** Direct mapping
of an existing timestamp is implemented. Assembly from the components
described below and time-zone conversion are not yet implemented.

Many provider tables do not contain a single ISO 8601 timestamp column.
Instead, time information may be stored in separate columns such as:

- `Year`
- `Month`
- `Day`
- `Hour`
- `Minute`
- `Second`

or as separate `Date` and `Time` columns.

ODIS2ODV supports this using `role = timeComponent`.

Columns with `role = timeComponent` are used to assemble the ODV timestamp column:

`yyyy-mm-ddThh:mm:ss.sss`

Therefore `targetColumn` is not required for time-component columns.
Each time-component column only needs to declare which part of the timestamp
it represents using `dateTimeComponent`.

Allowed `dateTimeComponent` values:

- `year`
- `month`
- `day`
- `hour`
- `minute`
- `second`
- `millisecond`
- `date`
- `time`

When `dateTimeComponent = date`, supported source-column formats are:

- `yyyy-mm-dd`
- `yyyy-mm`

When `dateTimeComponent = time`, supported source-column formats are:

- `hh:mm:ss.sss`
- `hh:mm:ss`
- `hh:mm`

Example:

```json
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

If a direct source column already maps to `yyyy-mm-ddThh:mm:ss.sss`, converters
SHOULD use the direct mapping and do not need time-component assembly.


## Auxiliary Column Examples

### Quality flag column

```json
{
  "@type": "PropertyValue",
  "name": "Temperature Flag",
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
      "value": "ARGO"
    },
    {
      "@type": "PropertyValue",
      "name": "relatedColumn",
      "value": "Temperature"
    }
  ]
}
```

### Standard-deviation column

```json
{
  "@type": "PropertyValue",
  "name": "Temperature std",
  "description": "Standard deviation of the temperature observation.",
  "unitText": "degrees Celsius",
  "additionalProperty": [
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

Auxiliary columns do not have their own ODV variable definitions because their
relationship to the measured variable is expressed through `relatedColumn`.
For a temperature variable, the table can therefore contain
`Temperature [degC]`, `QF`, `STANDARD_DEV`, in that order or with the
two auxiliary columns reversed. Only the main temperature variable receives
a `DataVariable` definition.

---


## Metadata Validation vs Data Validation

The JSON Schema validates the JSON-LD mapping metadata.

It can validate values that are present in the JSON-LD document, for example:

- `dataField`
- `dataType`
- `stationType`
- `role`
- `qualityFlagScheme`
- `dateTimeComponent`
- `significantDigits`
- `targetColumn`

It cannot validate values that occur only in the source data table, for example:

- `Type` column values (`C` or `B`)
- longitude and latitude numeric ranges
- timestamp component formats
- quality flag values

These checks are part of converter-level data validation. The reference
converter currently checks basic conversion structure, but systematic
metadata and source-value validation in the dedicated `validate` command
is not implemented yet.

---

## Processing Model

### Source Data Assumptions

ODIS2ODV assumes that the source dataset is represented as a
rectangular, column-oriented table in which each row corresponds to
one observation.

The current reference implementation accepts simple delimited records
without a full quoted-field CSV parser. General CSV quoting, delimiters inside
quoted values and multiline records need additional support.

Rows belonging to the same logical observation unit SHALL appear as
one contiguous block in the source table.

Within each logical observation unit, observations SHALL be ordered by
the declared primary variable (`primaryVariableTargetColumn`).

Converters MAY validate these assumptions and report violations as data
validation errors. Converters SHOULD NOT silently reorder observations unless
explicitly requested.

### Processing

A converter SHOULD:

1. Validate JSON-LD against the ODIS2ODV JSON Schema
2. Read the source file from `distribution.contentUrl` or a caller-supplied
   local file (the reference implementation currently requires the latter)
3. Apply dataset parsing metadata:
   - read column names from the 1-based `columnNameRow`
   - begin reading observations at the 1-based `dataStartRow`
   - use `columnSeparator`
   - apply `fillValue` if present
   - skip rows between `columnNameRow` and `dataStartRow`
4. Extract source-to-target mappings from `variableMeasured`
5. Map `role = meta` and `role = data` columns to ODV output columns using
   `targetColumn`
6. If needed, assemble `yyyy-mm-ddThh:mm:ss.sss` from `role = timeComponent`
   columns using `dateTimeComponent`; `targetColumn` is inferred for these columns
7. Attach auxiliary columns with `role = quality` or `role = standardDeviation` to their
   `relatedColumn`
8. Apply ODV-specific requirements, including generating `Type` from `stationType`
   (or B when omitted) only if no source column is mapped to `Type`, and applying
   `significantDigits` as display metadata without rounding source values
9. Emit an ODV Generic Spreadsheet using the output structure below.

This processing model describes the full profile; not all steps are implemented
in the current reference converter.

The converter MUST NOT rely on provider-specific APIs, web pages, or hidden
conventions. Provider-specific enrichment may happen before conversion, but the
resulting JSON-LD document MUST contain all information required for
deterministic conversion.

---

## ODV output structure and header mapping

The reference converter generates a UTF-8, tab-separated ODV Generic
Spreadsheet (header version `ODV Spreadsheet V4.8`). The global header
declares `Encoding`, `Version`, `DataField` and `DataType`. The output
also contains `MetaVariable` and `DataVariable` definitions, followed
by the table header and data records. Comment-only separator lines
(`//`) separate these sections.

### Column order

The reference converter uses a deterministic order:

1. Known core metadata: Cruise, Station, Type, yyyy-mm-ddThh:mm:ss.sss,
   Longitude, Latitude (when applicable).
2. Other metadata variables, in `variableMeasured` order.
3. Data variables, in `variableMeasured` order.

Each related variable's auxiliary columns are attached directly after it,
preserving their relative JSON-LD order. Other source columns are ignored
for output. Observation order is preserved.

### Core metadata definitions

| targetColumn | var_type | value_type |
| --- | --- | --- |
| Cruise | METACRUISE | INDEXED_TEXT |
| Station | METASTATION | TEXT:21 |
| Type | METATYPE | TEXT:2 |
| Longitude | METALONGITUDE | FLOAT |
| Latitude | METALATITUDE | FLOAT |
| Project Name | METAPROJECT | Determined from dataType |
| Other metadata | METABASIC | Determined from dataType |

The five core entries in the table (Cruise, Station, Type, Longitude, Latitude)
have inferred types. Project Name is a recognized ODV metadata kind but still
requires its explicit `role` and `dataType` in the current profile mapping.
The special timestamp column has no standalone `MetaVariable` definition.
`TEXT:21` for Station and `TEXT:2` for Type are current reference-writer
choices, not new JSON-LD fields; general text-length handling remains open.

The main-variable label is `targetColumn [unit]` when a unit is supplied,
otherwise just `targetColumn`. The same label is used in the variable
definition and table header. `Number` maps to FLOAT and `Text` to
INDEXED_TEXT where no core override applies.

### Variable-definition attributes

MetaVariable definitions contain `label`, `var_type`, `value_type`,
`qf_schema`, `significant_digits` and `comment`.

DataVariable definitions contain `label`, `value_type`, `qf_schema`,
`significant_digits`, `is_primary_variable`, `comment` and `key_variable`.
The corresponding `primaryVariableTargetColumn` is marked T, all other
data variables F. The `key_variable` attribute is empty in the reference
implementation; assignment to ODV's semantic key-variable catalogue is
intentionally deferred.

Quality flags and standard deviations do not get their own variable
definitions. The main-variable definitions follow the actual order of their
corresponding table columns for readability.

### Implementation considerations

The converter resolves source-column indices and prepares its output-column
list once when reading the source header. Data rows are processed and written
individually, so memory consumption does not scale with the number of source
records. A virtual source column is used for generated station type: its value
is appended to each parsed row before applying the common index-based mapping.
The reference writer uses `QSaveFile` for commit-on-success output.

---

## Validation

Validation requires:

- valid JSON syntax
- JSON Schema Draft 2020-12 validation
- presence of required schema.org metadata
- deterministic column mappings
- valid auxiliary-column relationships
- an existing primary data variable and unique explicit targetColumn values

The JSON Schema checks the structure and allowed values it can express.
Cross-entry constraints and source records must be checked separately. The
schema is not a substitute for the planned reference-converter validate
command; it also does not currently enforce every profile requirement
(e.g. presence of schemaVersion, dataset-level additionalProperty, or
qualityFlagScheme on every quality column). Providers should supply these
properties according to the profile.

Recommended command:

```bash
./jsonValidate.bash
```

---

## Repository Components

- `schema/odv-odis2odv.schema.json`  
  Machine-readable JSON Schema

- `profile/odis-profile-odv-generic-spreadsheet.md`  
  Human-readable ODIS profile

- `examples/`  
  Valid example datasets

- `tools/`  
  Validation utilities

- `converter/odisodv/`  
  C++/Qt reference converter

- `DEVELOPMENT_NOTES.md`  
  Progress, architecture and planned work

---

## Extensibility

Future extensions may support:

- multiple source files
- unit conversion rules
- additional source formats
- additional auxiliary-column roles
- explicit ODV key-variable associations

Extensions MUST preserve existing semantics.

---

## Summary

This profile enables:

- ODIS-compatible dataset publication
- schema.org-compatible JSON-LD metadata
- reproducible ODV Generic Spreadsheet generation
- clear separation between discovery metadata, ODV metadata,
  conversion rules, and auxiliary-column relationships
