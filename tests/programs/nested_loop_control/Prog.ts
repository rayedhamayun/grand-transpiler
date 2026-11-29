function isPrime(n: number): boolean {
    if (n < 2) {
        return false;
    }
    for (let d = 2; d * d <= n; d++) {
        if (n % d === 0) {
            return false;
        }
    }
    return true;
}

export function run(): void {
    let primes = "";
    let found = 0;
    for (let n = 2; found < 10; n++) {
        if (!isPrime(n)) {
            continue;
        }
        primes = primes + n + " ";
        found++;
    }
    console.log(primes);
    for (let row = 1; row <= 5; row++) {
        let line = "";
        for (let col = 1; col <= row; col++) {
            if (col === 4) {
                line = line + "...";
                break;
            }
            line = line + (row * col) + " ";
        }
        console.log(line);
    }
    let n = 1;
    let steps = 0;
    do {
        n = n * 3;
        steps++;
    } while (n < 500);
    console.log(n + " after " + steps);
    let pairs = 0;
    let i = 0;
    while (i < 6) {
        let j = i;
        while (true) {
            j++;
            if (j > 6) {
                break;
            }
            if ((i + j) % 3 !== 0) {
                continue;
            }
            pairs++;
        }
        i++;
    }
    console.log(pairs + " pairs");
}
