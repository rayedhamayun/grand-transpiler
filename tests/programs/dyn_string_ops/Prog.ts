export function run(): void {
    const first: any = "grand";
    const second: any = "transpiler";
    const joined: any = first + " " + second;
    console.log(joined);
    if (first == "grand") {
        console.log("first matches");
    }
    if (second != "grand") {
        console.log("second differs");
    }
    const copy: any = first;
    console.log(copy == first ? "same" : "different");
}
