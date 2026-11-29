export function run(): void {
    const nothing: any = null;
    if (nothing === null) {
        console.log("it is null");
    }
    const alias: any = nothing;
    console.log(alias === null ? "still null" : "changed");
}
