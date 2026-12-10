# V29 Gates

| Gate | Status | Evidence |
|---|---|---|
| G-VERSION | GREEN | VERSION_MANIFEST_PASS base=16.0.1, DOC_CONSISTENCY_PASS version=16.0.1 |
| G-LOCAL | GREEN | E-05 + final CTest 19/19 with forced stdlib backend |
| G-REPEAT | GREEN | two builds with SOURCE_DATE_EPOCH=1796935000: SHA-256 `cddd6d3bbf0953c3869cf69d5b883a3d0fd4f90edefea9364f5a33e810ae3085` both times |
| G-RELEASE | PENDING | v16.0.1 tag/release after commit |
| G-MAIN | PENDING | release commit on main |
| G-CLOUD | PENDING | alias from release commit + HTTP 200 |
| G-CI | PENDING | hosted workflow green on release commit |
