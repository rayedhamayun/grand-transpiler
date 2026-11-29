export function run(): void {
    let token: any = 3;
    let rounds = 0;
    while (token != "done") {
        rounds++;
        if (rounds >= 3) {
            token = "done";
        } else {
            token = rounds;
        }
    }
    console.log("rounds " + rounds + " ended with " + token);
    let n: any = 0;
    do {
        n = n + 2;
    } while (n < 7);
    console.log(n);
}
