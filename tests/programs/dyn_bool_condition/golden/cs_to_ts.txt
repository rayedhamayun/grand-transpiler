export function run(): void {
    let ready: any = false;
    let tries: any = 0;
    while (!ready) {
        tries++;
        ready = tries >= 3;
    }
    console.log("tries " + tries);
    const flag: any = tries > 2;
    console.log(flag ? "flag on" : "flag off");
}
