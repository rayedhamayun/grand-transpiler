export function run(): void {
    const one: any = 1;
    const two: any = 2;
    const a: any = "a";
    console.log(one + two + a);
    console.log(a + one + two);
    console.log(a + (one + two));
}
