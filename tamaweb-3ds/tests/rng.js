(() => { let s = 12345; Math.random = () => { s = (s * 16807) % 2147483647; return s / 2147483647; }; return "rng"; })()
