export function run(): void {
    let x: any = null;
    if (x === null) {
        console.log("empty");
    }
    x = 3;
    if (x !== null) {
        console.log(x + 1);
    }
}
