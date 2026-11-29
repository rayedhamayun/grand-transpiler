export function run(): void {
    const n: any = 1234;
    const a: any = "" + n;
    const b: any = n + "";
    const c: any = n + 1 + "!";
    const d: any = "!" + n + 1;
    console.log(a + " " + b + " " + c + " " + d);
    console.log(a.length + b.length + c.length + d.length);
    console.log(a === b ? "equal" : "different");
}
