export function run(): void {
    const a: any = 5;
    const b: any = a;
    let c: any = b;
    c = c * 3;
    const d: any = c;
    console.log(d);
    const e: any = d + a;
    console.log(e);
}
