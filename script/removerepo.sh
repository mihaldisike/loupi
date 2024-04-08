#!/bin/bash
# Define the repository names and partial name pattern

    repository_names=("h264" "non-oss")
    partial_name="264"  # Replace with the partial name you want to match

    repo_list=$(zypper repos --uri | awk '{if (NR>2) print $3}')

    for repo_uri in $repo_list; do
    repo_name=$(basename $repo_uri)
    for target_name in "${repository_names[@]}"; do
        if [[ $repo_name == *$target_name* || $repo_name == *$partial_name* ]]; then
            sudo zypper removerepo $repo_name
            break  # Exit the inner loop when a match is found
        fi
    done
done
