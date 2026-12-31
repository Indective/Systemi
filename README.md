# systemi

[![GitHub](https://img.shields.io/badge/GitHub-Indective%2FSystemi-181717?logo=github&logoColor=white)](https://github.com/Indective/Systemi)
![C](https://img.shields.io/badge/C-00599C?logo=c&logoColor=white)
![Linux](https://img.shields.io/badge/Linux-FCC624?logo=linux&logoColor=black)
![CMake](https://img.shields.io/badge/CMake-064F8C?logo=cmake&logoColor=white)

`systemi` process supervisor written in C ,it starts programs described in a
JSON configuration, observes their exit status, and restarts them according to
their configured policy and cooldown.

## Features

- Launch multiple configured processes.
- Restart policies: `never`, `always`, `on success`, and `on failure`.
- Per-process restart limits and fixed cooldown periods.
- Log supervisor and child lifecycle events to a file.
- Handle `SIGTERM` to request supervisor shutdown and terminate managed
  children.

## Requirements

- CMake 4.0 or newer.
- A C17 compiler.
- A POSIX environment providing `fork()`, `execvp()`, `waitpid()`, and POSIX
  signals.
- Network access during the initial CMake configure, to fetch cJSON.

## Build

From the project directory:

```sh
cmake -S . -B build
cmake --build build
```

The executable is written to the project root as `systemi`.

## Configuration

The configuration is a JSON object with a `processes` array. Each process
requires:

| Key | Type | Meaning |
| --- | --- | --- |
| `name` | string | Name used to identify the process in logs. |
| `argv` | array of strings | Executable and its arguments. The first entry is the executable; it is searched for using `execvp()`. |
| `restart` | string | One of `never`, `always`, `on success`, or `on failure`. |
| `max_restarts` | non-negative integer | Maximum number of restarts after the initial launch. |
| `cooldown period` | non-negative double | Approximate delay, in seconds, before an eligible restart. |

Example:

```json
{
  "processes": [
    {
      "name": "worker",
      "argv": ["./worker", "--verbose"],
      "restart": "on failure",
      "max_restarts": 3,
      "cooldown period": 2
    }
  ]
}
```

`max_restarts` does not include the initial launch. For example, a process with
`max_restarts` set to `2` can run up to three times: once initially and twice
more if its restart policy allows it.

The restart policies behave as follows:

- `never`: do not restart after exit.
- `always`: restart after any exit, up to the configured limit.
- `on success`: restart only after exit status `0`.
- `on failure`: restart after a non-zero exit status or termination by signal.

The supervisor supports up to 50 configured processes. Relative executable
paths are resolved from the supervisor's current working directory.
Cooldowns are advanced by a 100 ms event-loop timeout, so actual restart timing
is approximate and may be slightly longer than the configured duration.

## Run

Pass the configuration path and log-file path:

```sh
./systemi system1.json systemi.log
```

The specified log file is truncated at startup. Use a different filename when
you want to keep a previous run's log.

Send `SIGTERM` to the supervisor to request shutdown. It sends `SIGTERM` to
currently running children and waits for them to exit.

## Example configurations and helper programs

- `system1.json` configures one crashing test program with an `on failure`
  restart policy.
- `system2.json` demonstrates two programs with separate restart limits and
  cooldowns.
- `tests/src/` contains source for helper programs; `tests/exec/` contains
  corresponding executables used by the example configurations.

## Limitations

this isnt a flushed out sysemd copy, errors may occour.

## License

This project is licensed under the MIT License.

See the [LICENSE](LICENSE) file for more information.

## Contributing

Any contributions you make are greatly appreciated.

If you have a suggestion that would make this better, please fork the repo and create a pull request. You can also simply open an issue with the tag "enhancement".
