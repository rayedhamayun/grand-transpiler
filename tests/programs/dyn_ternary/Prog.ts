export function run(): void {
    for (let i = 0; i < 4; i++) {
        const size: any = i < 2 ? "small" : "large";
        const score: any = i % 2 == 0 ? i * 10 : i;
        console.log(size + " " + score);
    }
}
