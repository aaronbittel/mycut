# mycut

A simple C implementation of `cut` for extracting fields from delimited files.

## Usage

```bash
./mycut [OPTIONS] <file>
```

### Options

| Option | Description |
|---|---|
| `-f<list>` | Select fields (e.g. `-f1,2,3`) |
| `-d<c>` | Set field delimiter (default: tab) |
| `-h`, `--help` | Display help |

## Examples

```bash
# Extract fields 1 and 3
mycut -f1,3 input.tsv

# Change delimiter to comma
mycut -f1,2 -d, input.csv

# Display help
mycut --help
```

## Build

```bash
make
```

## Challenge

Built as part of the [Build Your Own cut
Tool](https://codingchallenges.fyi/challenges/challenge-cut) coding challenge by Coding
Challenges.
