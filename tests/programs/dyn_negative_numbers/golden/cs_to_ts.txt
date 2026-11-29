export function run(): void {
    const a: any = -7;
    const b: any = 3;
    console.log(a % b);
    console.log(a * b);
    console.log(-a - b);
    console.log(Math.trunc(a / b));
    console.log(a < -b ? "less" : "not less");
}
