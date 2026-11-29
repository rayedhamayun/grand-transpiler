let counter: any = 0;
let log: any = "";

function bump(by: any): void {
    counter += by;
    log = log + "+" + by;
}

export function run(): void {
    bump(2);
    bump(5);
    bump(1);
    console.log(counter);
    console.log(log);
}
