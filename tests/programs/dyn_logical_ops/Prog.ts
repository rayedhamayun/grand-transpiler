export function run(): void {
    const low: any = 2;
    const high: any = 9;
    const name: any = "mid";
    if (low < 5 && high > 5) {
        console.log("straddles");
    }
    if (low > 5 || name == "mid") {
        console.log("either");
    }
    const both: any = low < high && name != "";
    console.log(both ? "both" : "not both");
}
