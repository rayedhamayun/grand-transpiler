public class Prog {
    public static void run() {
        String first = "grand";
        String second = "transpiler";
        String joined = first + " " + second;
        System.out.println(joined);
        if (first.equals("grand")) {
            System.out.println("first matches");
        }
        if (!second.equals("grand")) {
            System.out.println("second differs");
        }
        String copy = first;
        System.out.println(copy.equals(first) ? "same" : "different");
    }
}
