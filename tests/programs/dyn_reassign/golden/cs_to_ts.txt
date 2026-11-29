export function run(): void {
    let x: any = 1;
    console.log(x);
    x = 10;
    console.log(x);
    x = x + x;
    console.log(x);
    let s: any = "a";
    s = s + "b";
    s = "c" + s;
    console.log(s);
}
