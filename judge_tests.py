#!/usr/bin/env python3
from judge import Case, Task, official_case, validate


def check(name, case, entries, expect_valid, expect_value=None):
    errors, value = validate(case, entries)
    assert (not errors) == expect_valid, (name, errors, value)
    if expect_value is not None:
        assert value == expect_value, (name, value, expect_value)
    print(name, 'ok', 'V', value, 'errors', errors[:2])


def main():
    official_entries = [
        (0, 1, 0, 1, 1),
        (1, 1, 1, 2, 1),
        (2, 1, 2, 3, 1),
        (2, 2, 0, 3, 1),
        (2, 2, 1, 5, 1),
    ]
    check('official_example', official_case(), official_entries, True, 15)

    cross = Case(2, 2, 2, [6, 10], [
        Task(1, 0, [1, 1], [(0, 1, 3)]),
        Task(2, 0, [1, 1], [(0, 1, 4)]),
    ])
    cross_entries = [
        (0, 1, 0, 1, 1), (0, 1, 1, 2, 2),
        (0, 2, 0, 3, 1), (0, 2, 1, 4, 1),
    ]
    check('cross_gpu_source_release_at_consumer_start', cross, cross_entries, True, 13)

    alloc_before_release = Case(2, 1, 2, [5], [
        Task(1, 0, [1, 1], [(0, 1, 3)]),
        Task(2, 0, [1, 1], [(0, 1, 3)]),
    ])
    bad_entries = [
        (0, 1, 0, 1, 1), (0, 1, 1, 3, 1),
        (0, 2, 0, 3, 1), (0, 2, 1, 4, 1),
    ]
    check('allocations_precede_releases', alloc_before_release, bad_entries, False)


if __name__ == '__main__':
    main()
