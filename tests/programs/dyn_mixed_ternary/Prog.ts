export function run(): void {
    for (let i = 0; i < 3; i++) {
        const v = i == 1 ? "one" : i * 10;
        console.log("value " + v);
    }
}
