public class Prog {
    public static void run() {
        int low = 2;
        int high = 9;
        String name = "mid";
        if (low < 5 && high > 5) {
            System.out.println("straddles");
        }
        if (low > 5 || name.equals("mid")) {
            System.out.println("either");
        }
        boolean both = low < high && !name.equals("");
        System.out.println(both ? "both" : "not both");
    }
}
