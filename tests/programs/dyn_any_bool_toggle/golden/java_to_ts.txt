export function run(): void {
    let on: any = false;
    let flips = 0;
    for (let i = 0; i < 5; i++) {
        on = !on;
        if (on) {
            flips++;
        }
    }
    console.log(flips + (on ? " on" : " off"));
    const both: any = on && flips > 2;
    console.log(both ? "both" : "not both");
}
