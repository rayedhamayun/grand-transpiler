export function run(): void {
    let x: any = 0;
    while (typeof x === "number" && x < 4) {
        x = x + 1;
    }
    console.log(x);
    x = "end";
    console.log(x);
}
